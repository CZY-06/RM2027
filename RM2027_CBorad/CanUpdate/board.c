#include "update.h"
#include "can.h"
#include "usart.h"

void SysTick_Handler(void) { HAL_IncTick(); }
void Error_Handler(void) { NVIC_SystemReset(); }

static void start_clock(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef bus = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 6;
    osc.PLL.PLLN = 168;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 4;
    bus.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    bus.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    bus.AHBCLKDivider = RCC_SYSCLK_DIV1;
    bus.APB1CLKDivider = RCC_HCLK_DIV4;
    bus.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK ||
        HAL_RCC_ClockConfig(&bus, FLASH_LATENCY_5) != HAL_OK) Error_Handler();
}

const uint8_t *flash_at(uint32_t address) { return (const uint8_t *)address; }

#ifndef BRIDGE
bool erase_slot(uint32_t base)
{
    if (base != ACTIVE && base != STAGING) return false;
    FLASH_EraseInitTypeDef request = {0};
    request.TypeErase = FLASH_TYPEERASE_SECTORS;
    request.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    request.Sector = base == ACTIVE ? FLASH_SECTOR_4 : FLASH_SECTOR_8;
    request.NbSectors = base == ACTIVE ? 2 : 1;  /* 4..5 or 8 */
    uint32_t failed;
    if (HAL_FLASH_Unlock() != HAL_OK) return false;
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&request, &failed);
    HAL_FLASH_Lock();
    return status == HAL_OK;
}

bool write_word(uint32_t address, uint32_t value)
{
    if (address < ACTIVE || (address >= APP_BASE + MAX_SIZE && address < STAGING) ||
        address >= STAGE_END || (address & 3))
        return false;
    volatile uint32_t *dest = (volatile uint32_t *)address;
    if (*dest == value) return true;
    if (*dest != UINT32_MAX || HAL_FLASH_Unlock() != HAL_OK) return false;
    HAL_StatusTypeDef status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, value);
    HAL_FLASH_Lock();
    return status == HAL_OK && *dest == value;
}
#endif

static void start_can(void)
{
    MX_CAN1_Init();
    CAN_FilterTypeDef filter = {0};
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14;
#ifdef BRIDGE
    uint32_t id = ACK_ID;
#else
    uint32_t id = REQUEST_ID;
#endif
    /* Extended data frames only, opcode in the low eight bits. */
    filter.FilterIdHigh = id >> 13;
    filter.FilterIdLow = ((id << 3) | CAN_ID_EXT) & 0xffff;
    filter.FilterMaskIdHigh = 0xffff;
    filter.FilterMaskIdLow = 0xf806;
    if (HAL_CAN_ConfigFilter(&hcan1, &filter) != HAL_OK ||
        HAL_CAN_Start(&hcan1) != HAL_OK) Error_Handler();
}

static bool send_frame(uint32_t id, uint32_t arg, uint32_t value)
{
    CAN_TxHeaderTypeDef tx = {0};
    tx.ExtId = id;
    tx.IDE = CAN_ID_EXT;
    tx.RTR = CAN_RTR_DATA;
    tx.DLC = 8;
    uint32_t words[2] = {arg, value}, mailbox;
    return HAL_CAN_AddTxMessage(&hcan1, &tx, (uint8_t *)words, &mailbox) == HAL_OK;
}

static bool read_frame(uint32_t *id, uint32_t words[2])
{
    CAN_RxHeaderTypeDef rx;
    if (!HAL_CAN_GetRxFifoFillLevel(&hcan1, CAN_RX_FIFO0) ||
        HAL_CAN_GetRxMessage(&hcan1, CAN_RX_FIFO0, &rx, (uint8_t *)words) != HAL_OK ||
        rx.IDE != CAN_ID_EXT || rx.RTR != CAN_RTR_DATA || rx.DLC != 8) return false;
    *id = rx.ExtId;
    return true;
}

#ifdef BRIDGE
uint32_t exchange(uint8_t op, uint32_t arg, uint32_t value)
{
    uint32_t timeout = (op == BEGIN || op == FINISH) ? 20000 : 12;
    for (int attempt = 0; attempt < 3; ++attempt) {
        if (!send_frame(REQUEST_ID | op, arg, value)) {
            HAL_Delay(2);
            continue;
        }
        uint32_t start = HAL_GetTick();
        while (HAL_GetTick() - start < timeout) {
            uint32_t id, words[2];
            if (read_frame(&id, words) && id == (ACK_ID | op) && words[0] == arg)
                return words[1];
        }
    }
    return TIMEOUT;
}

static bool read_bytes(uint8_t *p, uint16_t n, uint32_t timeout)
{
    return HAL_UART_Receive(&huart1, p, n, timeout) == HAL_OK;
}

static bool read_encoded(uint8_t *p, uint16_t count)
{
    return read_bytes(p, 2 * count, 120) && decode_pairs(p, count);
}

static void bridge(bool have_app)
{
    uint32_t start = HAL_GetTick(), last = start - 100;
    bool locked = false;
    while (locked || !have_app || HAL_GetTick() - start < 2200) {
        if (!locked && (!have_app || HAL_GetTick() - start < 1800) &&
            HAL_GetTick() - last >= 100) {
            uint8_t ready[] = "CBOARD-IAP2\n";
            HAL_UART_Transmit(&huart1, ready, sizeof ready - 1, 10);
            last = HAL_GetTick();
        }
        uint8_t packet[4 + 2 * (12 + CHUNK)];
        if (!read_bytes(packet, 1, 5) || packet[0] != 0xe7 ||
            !read_bytes(packet + 1, 1, 10) || packet[1] != 0xb1 ||
            !read_encoded(packet + 2, 2) || packet[3] > CHUNK / 4) continue;
        uint32_t size = 16 + packet[3] * 4;
        if (!read_encoded(packet + 4, size - 4)) continue;
        if (!locked && packet[2] != HELLO) continue;
        uint32_t result = forward(packet, size);
        if (result != BAD_PACKET) locked = true;
        uint8_t response[16];
        make_response(packet, result, response);
        HAL_UART_Transmit(&huart1, response, sizeof response, 10);
    }
}
#else
static void receiver(bool have_app)
{
    uint32_t start = HAL_GetTick();
    bool locked = false;
    while (locked || !have_app || HAL_GetTick() - start < 3000) {
        uint32_t id, words[2];
        if (!read_frame(&id, words) || (id & ~255u) != REQUEST_ID) continue;
        uint8_t op = id & 255;
        uint32_t result = receive_command(op, words[0], words[1]);
        if (op == HELLO && result == OK) locked = true;
        bool sent = send_frame(ACK_ID | op, words[0], result);
        if (sent && op == HELLO && words[0] == AUTO_RUN && result == OK) {
            /* Leave time for the final CAN ACK to go out before reset. */
            HAL_Delay(30);
            NVIC_SystemReset();
        }
    }
}
#endif

static void launch(void)
{
    HAL_CAN_Stop(&hcan1);
    __HAL_FLASH_DATA_CACHE_ENABLE();
    if (HAL_RCC_DeInit() != HAL_OK) Error_Handler();
    HAL_DeInit();
    __disable_irq();
    SysTick->CTRL = 0;
    SysTick->VAL = 0;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;
    for (unsigned i = 0; i < 8; ++i) {
        NVIC->ICER[i] = UINT32_MAX;
        NVIC->ICPR[i] = UINT32_MAX;
    }
    SCB->VTOR = APP_BASE;
    __DSB();
    __ISB();
    const uint32_t *vectors = (const uint32_t *)APP_BASE;
    __asm volatile("msr msp, %0\n cpsie i\n bx %1" ::
                   "r"(vectors[0]), "r"(vectors[1]) : "memory");
    __builtin_unreachable();
}

int main(void)
{
    HAL_Init();
    start_clock();
    __HAL_FLASH_DATA_CACHE_DISABLE();
    __HAL_FLASH_DATA_CACHE_RESET();
    start_can();
#ifdef BRIDGE
    MX_USART1_UART_Init();
    bridge(valid_slot(ACTIVE, LOWER_TAG));
#else
    receiver(recover());
#endif
    launch();
}
