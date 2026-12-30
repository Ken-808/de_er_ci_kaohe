//
// bsp_w25q64.c —— 喵板外置 Flash：W25Q64JV（8 MB，OCTOSPI2 / Port 1）
//
// 命令（全用单线间接模式）：
//   0x9F 读 JEDEC ID（3 字节，期望 EF 40 17）
//   0x06 写使能（写/擦前必须发）
//   0x05 读状态：bit0 = WIP（忙）
//   0x20 扇区擦除（4 KB，指令 + 24位地址，无数据）
//   0x02 页编程（256 B 内，指令 + 24位地址 + 数据）
//   0x03 读数据（指令 + 24位地址 + 数据）
//

#include "bsp_w25q64.h"
#include "octospi.h"                    /* hospi2 (OCTOSPI2) */
#include "main.h"                       /* HAL_Delay */
#include <string.h>                     /* memset */

#define W25Q64_OSPI_TIMEOUT   1000U

/* 通用命令：instruction + (可选)24位地址 + (可选)数据段 */
static int w25q64_cmd(uint8_t instruction, uint32_t addr, bool has_addr,
                      uint8_t *buf, uint32_t len, bool is_read)
{
    OSPI_RegularCmdTypeDef cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.OperationType       = HAL_OSPI_OPTYPE_COMMON_CFG;
    cmd.FlashId             = HAL_OSPI_FLASH_ID_1;
    cmd.Instruction         = instruction;
    cmd.InstructionMode     = HAL_OSPI_INSTRUCTION_1_LINE;
    cmd.InstructionSize     = HAL_OSPI_INSTRUCTION_8_BITS;
    cmd.InstructionDtrMode  = HAL_OSPI_INSTRUCTION_DTR_DISABLE;
    cmd.Address             = addr;
    cmd.AddressMode         = has_addr ? HAL_OSPI_ADDRESS_1_LINE : HAL_OSPI_ADDRESS_NONE;
    cmd.AddressSize         = HAL_OSPI_ADDRESS_24_BITS;
    cmd.AddressDtrMode      = HAL_OSPI_ADDRESS_DTR_DISABLE;
    cmd.AlternateBytesMode  = HAL_OSPI_ALTERNATE_BYTES_NONE;
    cmd.DataMode            = (len > 0) ? HAL_OSPI_DATA_1_LINE : HAL_OSPI_DATA_NONE;
    cmd.NbData              = len;
    cmd.DataDtrMode         = HAL_OSPI_DATA_DTR_DISABLE;
    cmd.DummyCycles         = 0;
    cmd.DQSMode             = HAL_OSPI_DQS_DISABLE;
    cmd.SIOOMode            = HAL_OSPI_SIOO_INST_EVERY_CMD;

    if (HAL_OSPI_Command(&hospi2, &cmd, W25Q64_OSPI_TIMEOUT) != HAL_OK)
        return -1;

    if (len > 0)
    {
        HAL_StatusTypeDef st;
        if (is_read)
            st = HAL_OSPI_Receive(&hospi2, buf, W25Q64_OSPI_TIMEOUT);
        else
            st = HAL_OSPI_Transmit(&hospi2, buf, W25Q64_OSPI_TIMEOUT);
        if (st != HAL_OK)
            return -2;
    }
    return 0;
}

/* 等 Flash 忙完：读状态寄存器 0x05，bit0=WIP */
bool bsp_w25q64_is_busy(void)
{
    uint8_t st = 0;
    if (w25q64_cmd(0x05, 0, false, &st, 1, true) != 0)
        return true;
    return (st & 0x01) != 0;
}

static int w25q64_wait_idle(void)
{
    for (uint32_t i = 0; i < 2000U; i++)        /* 最多 ~2 s */
    {
        if (!bsp_w25q64_is_busy())
            return 0;
        HAL_Delay(1);
    }
    return -1;
}

uint32_t bsp_w25q64_read_id(void)
{
    uint8_t id[3] = {0};
    if (w25q64_cmd(0x9F, 0, false, id, 3, true) != 0)
        return 0;
    return ((uint32_t)id[0] << 16) | ((uint32_t)id[1] << 8) | id[2];
}

int bsp_w25q64_read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    return w25q64_cmd(0x03, addr, true, buf, len, true);
}

/* 不擦除，只写（地址范围应已擦成 0xFF）；按 256B 页边界拆 */
int bsp_w25q64_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    while (len > 0)
    {
        uint32_t chunk = W25Q64_PAGE_SIZE - (addr % W25Q64_PAGE_SIZE);
        if (chunk > len) chunk = len;

        if (w25q64_cmd(0x06, 0, false, NULL, 0, false) != 0) return -1;   /* 写使能 */
        if (w25q64_cmd(0x02, addr, true, (uint8_t *)data, chunk, false) != 0) return -2;
        if (w25q64_wait_idle() != 0) return -3;

        addr += chunk;
        data += chunk;
        len  -= chunk;
    }
    return 0;
}

int bsp_w25q64_erase_sector(uint32_t addr)
{
    addr &= ~(W25Q64_SECTOR_SIZE - 1U);         /* 对齐到扇区 */

    if (w25q64_cmd(0x06, 0, false, NULL, 0, false) != 0) return -1;       /* 写使能 */
    if (w25q64_cmd(0x20, addr, true, NULL, 0, false) != 0) return -2;    /* 扇区擦除 */
    return w25q64_wait_idle();
}

int bsp_w25q64_erase(uint32_t addr, uint32_t len)
{
    uint32_t end = addr + len;
    addr &= ~(W25Q64_SECTOR_SIZE - 1U);

    for (; addr < end; addr += W25Q64_SECTOR_SIZE)
    {
        int r = bsp_w25q64_erase_sector(addr);
        if (r != 0) return r;
    }
    return 0;
}
