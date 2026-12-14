#include "update.h"
#include <string.h>

uint32_t checksum(const void *data, uint32_t length)
{
    const uint8_t *p = data;
    uint32_t crc = UINT32_MAX;
    while (length--) {
        crc ^= *p++;
        for (int i = 0; i < 8; ++i)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

static uint32_t word(const uint8_t *p)
{
    uint32_t value;
    memcpy(&value, p, sizeof value);
    return value;
}

static bool size_ok(uint32_t n, uint32_t role)
{
    uint32_t limit = role == LOWER_TAG ? LOWER_MAX : MAX_SIZE;
    return n >= 0x204 && n <= limit && !(n & 3u);
}

static bool image_ok(uint32_t base, uint32_t n, uint32_t crc, uint32_t role)
{
    const uint8_t *p = flash_at(base + HEADER);
    uint32_t sp = word(p), pc = word(p + 4);
    return size_ok(n, role) && sp > 0x20000000 && sp <= 0x20020000 && !(sp & 7u)
        && (pc & 1u) && pc >= APP_BASE + 0x200 && pc < APP_BASE + n
        && word(p + 0x1fc) == role && checksum(p, n) == crc;
}

bool valid_slot(uint32_t base, uint32_t role)
{
    const uint8_t *p = flash_at(base);
    return word(p) == role && image_ok(base, word(p + 4), word(p + 8), role);
}

#ifndef BRIDGE
static bool installed(uint32_t size, uint32_t crc)
{
    const uint8_t *header = flash_at(ACTIVE);
    return word(header + 4) == size && word(header + 8) == crc
        && valid_slot(ACTIVE, UPPER_TAG);
}

static bool pending(void)
{
    const uint8_t *p = flash_at(STAGING);
    return word(p + 12) == READY && word(p + 16) == UINT32_MAX
        && valid_slot(STAGING, UPPER_TAG);
}

/* Commit the tag last. At reset we only copy a fully verified pending image. */
static bool commit(uint32_t base, uint32_t n, uint32_t crc)
{
    return write_word(base + 4, n) && write_word(base + 8, crc)
        && write_word(base, UPPER_TAG);
}

bool recover(void)
{
    const uint8_t *stage = flash_at(STAGING);
    if (!pending())
        return valid_slot(ACTIVE, UPPER_TAG);

    uint32_t n = word(stage + 4), crc = word(stage + 8);
    if (!installed(n, crc)) {
        if (!erase_slot(ACTIVE)) return false;
        for (uint32_t i = 0; i < n; i += 4)
            if (!write_word(APP_BASE + i, word(stage + HEADER + i))) return false;
        if (!commit(ACTIVE, n, crc) || !installed(n, crc))
            return false;
    }
    /* READY need not be reprogrammed. A separate erased word marks completion. */
    return write_word(STAGING + 16, 0);
}

static uint32_t length, expected_crc, next;
static enum { IDLE, CONNECTED, RECEIVING, COMPLETE } state;

uint32_t receive_command(uint8_t op, uint32_t arg, uint32_t value)
{
    if (op == HELLO) {
        if (arg == AUTO_RUN) {
            if (state != CONNECTED && state != COMPLETE) return BAD_STATE;
            if (pending() || word(flash_at(ACTIVE + 8)) != value ||
                !valid_slot(ACTIVE, UPPER_TAG)) return BAD_IMAGE;
            return OK;
        }
        if ((arg != UPPER_TAG && arg != AUTO_ENTER) || value != APP_BASE)
            return BAD_PACKET;
        state = CONNECTED;
        return OK;
    }
    if (state == IDLE) return BAD_STATE;
    if (op == BEGIN) {
        if (!size_ok(arg, UPPER_TAG)) return BAD_SIZE;
        if (state == RECEIVING)
            return !next && arg == length && value == expected_crc ? OK : BAD_STATE;
        /* Never erase the only verified copy after an interrupted installation. */
        if (state != CONNECTED || pending()) return BAD_STATE;
        if (installed(arg, value)) return CURRENT;
        if (!erase_slot(STAGING)) return WRITE_ERROR;
        length = arg;
        expected_crc = value;
        next = 0;
        state = RECEIVING;
        return OK;
    }
    if (state == COMPLETE && op == FINISH && arg == length && value == expected_crc)
        return OK;
    if (state != RECEIVING) return BAD_STATE;
    if (op == DATA) {
        if ((arg & 3u) || arg >= length || arg > next) return ORDER;
        uint32_t addr = STAGING + HEADER + arg;
        if (arg < next) return word(flash_at(addr)) == value ? OK : ORDER;
        if (!write_word(addr, value)) return WRITE_ERROR;
        next += 4;
        return OK;
    }
    if (op != FINISH || next != length || arg != length || value != expected_crc)
        return ORDER;
    if (!image_ok(STAGING, length, value, UPPER_TAG)) return BAD_IMAGE;
    if (!commit(STAGING, length, value) || !write_word(STAGING + 12, READY))
        return WRITE_ERROR;
    if (!recover() || !installed(length, expected_crc)) return WRITE_ERROR;
    state = COMPLETE;
    return OK;
}
#endif

#if defined(BRIDGE) || defined(HOST_TEST)
/* All host bytes stay outside the ASCII keyboard protocol, even after reset.
 * Decode in place. Each input pair produces one byte. */
bool decode_pairs(uint8_t *p, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        uint8_t hi = p[2*i], lo = p[2*i + 1];
        if ((hi & 0xf0) != 0x80 || (lo & 0xf0) != 0x90) return false;
        p[i] = (uint8_t)((hi << 4) | (lo & 15));
    }
    return true;
}

/* UART: magic, opcode, number of data words, offset/length, value, data, CRC32. */
uint32_t forward(const uint8_t *p, uint32_t size)
{
    if (size < 16 || size > CHUNK + 16 || p[0] != 0xe7 || p[1] != 0xb1 ||
        size != 16u + 4u * p[3] || checksum(p, size - 4) != word(p + size - 4))
        return BAD_PACKET;
    uint8_t op = p[2];
    uint32_t arg = word(p + 4), value = word(p + 8);
    if (op == DATA) {
        if (!p[3] || value || (arg & 3u) || arg > MAX_SIZE - 4u * p[3]) return BAD_PACKET;
        for (uint32_t i = 0; i < 4u * p[3]; i += 4) {
            uint32_t status = exchange(DATA, arg + i, word(p + 12 + i));
            if (status != OK) return status;
        }
        return OK;
    }
    if (p[3] || (op != BEGIN && op != FINISH && op != HELLO)) return BAD_PACKET;
    return exchange(op, arg, value);
}

void make_response(const uint8_t *packet, uint32_t status, uint8_t response[16])
{
    memcpy(response, packet, 8);
    response[2] |= 0x80;
    response[3] = 0;
    memcpy(response + 8, &status, 4);
    uint32_t crc = checksum(response, 12);
    memcpy(response + 12, &crc, 4);
}
#endif
