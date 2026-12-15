#ifndef CBOARD_CAN_UPDATE_H
#define CBOARD_CAN_UPDATE_H               /*!< 防止重复包含升级协议头文件。 */
#include <stdbool.h>
#include <stdint.h>

/* Upper updates use sector 8 only for staging. Preserve sectors 9..11. */
#define ACTIVE     0x08010000u            /*!< 当前应用分区的镜像头起始地址。 */
#define STAGING    0x08080000u            /*!< 上板暂存区起始地址，对应扇区 8。 */
#define HEADER     0x200u                 /*!< Flash 内应用头预留长度（字节）。 */
#define APP_BASE   (ACTIVE + HEADER)      /*!< 应用向量表及固件正文的起始地址。 */
#define STAGE_END  0x080a0000u            /*!< 暂存区结束地址（不含），之后为保留数据。 */
#define MAX_SIZE   (STAGE_END - STAGING - HEADER)/*!< 上板固件正文最大长度（字节）。 */
#define LOWER_MAX  (STAGING - APP_BASE)   /*!< 下板固件正文最大长度（字节）。 */
#define UPPER_TAG  0x31505543u            /*!< 上板应用角色标记 CUP1，按小端序存储。 */
#define LOWER_TAG  0x314f4c43u            /*!< 下板应用角色标记 CLO1，按小端序存储。 */
#define READY      0x31444e50u            /*!< 暂存镜像已校验并等待安装的标记 PND1。 */
#define CHUNK      256u                   /*!< 一次 UART 数据请求允许携带的固件字节数上限。 */
#define REQUEST_ID 0x18ce1000u            /*!< CAN1 升级请求扩展帧 ID 基址，与命令号组合。 */
#define ACK_ID     0x18ce1100u            /*!< CAN1 升级应答扩展帧 ID 基址，与命令号组合。 */
/* HELLO subcommands travel through the installed IAP2 lower bridge. */
#define AUTO_ENTER 0x41555434u            /*!< HELLO 子命令，请求上板应用复位并进入引导。 */
#define AUTO_RUN   0x52554e34u            /*!< HELLO 子命令，请求启动已经校验的上板镜像。 */
#define AUTO_CHECK 0x43484b34u            /*!< HELLO 子命令，请求运行中的上板应用核对 CRC32。 */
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
