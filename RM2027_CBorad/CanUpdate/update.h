#ifndef CBOARD_CAN_UPDATE_H
#define CBOARD_CAN_UPDATE_H
#include <stdbool.h>
#include <stdint.h>

/* Upper updates use sector 8 only for staging. Preserve sectors 9..11. */
#define ACTIVE     0x08010000u
#define STAGING    0x08080000u
#define HEADER     0x200u
#define APP_BASE   (ACTIVE + HEADER)
#define STAGE_END  0x080a0000u
#define MAX_SIZE   (STAGE_END - STAGING - HEADER)
#define LOWER_MAX  (STAGING - APP_BASE)
#define UPPER_TAG  0x31505543u
#define LOWER_TAG  0x314f4c43u
#define READY      0x31444e50u
#define CHUNK      256u
#define REQUEST_ID 0x18ce1000u
#define ACK_ID     0x18ce1100u
/* HELLO subcommands travel through the installed IAP2 lower bridge. */
#define AUTO_ENTER 0x41555434u
#define AUTO_RUN   0x52554e34u
#define AUTO_CHECK 0x43484b34u
enum { HELLO = 1, BEGIN, DATA, FINISH };
enum { OK, BAD_SIZE, ORDER, WRITE_ERROR, BAD_IMAGE, TIMEOUT, BAD_PACKET, BAD_STATE, CURRENT };

uint32_t checksum(const void *data, uint32_t length);
const uint8_t *flash_at(uint32_t address);
bool erase_slot(uint32_t base);
bool write_word(uint32_t address, uint32_t value);
bool valid_slot(uint32_t base, uint32_t role);
bool recover(void);
uint32_t receive_command(uint8_t op, uint32_t arg, uint32_t value);
uint32_t exchange(uint8_t op, uint32_t arg, uint32_t value);
bool decode_pairs(uint8_t *p, uint32_t count);
uint32_t forward(const uint8_t *packet, uint32_t size);
void make_response(const uint8_t *packet, uint32_t status, uint8_t response[16]);
#endif
