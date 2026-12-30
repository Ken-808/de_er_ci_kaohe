//
// bsp_w25q64.h —— 喵板外置 Flash：W25Q64JV（8 MB，OCTOSPI2 / Port 1）
// 参考：damiao_mc02_bsp 的 octospi.c（引脚 + 初始化参数）
// 说明：先用单线间接模式（0x03 读 / 0x02 页编程 / 0x20 扇区擦 / 0x05 状态）
//

#ifndef BSP_W25Q64_H
#define BSP_W25Q64_H

#include <stdint.h>
#include <stdbool.h>

#define W25Q64_PAGE_SIZE     256U
#define W25Q64_SECTOR_SIZE   4096U
#define W25Q64_SIZE          0x800000UL   /* 8 MB */

/* JEDEC ID（W25Q64JV 应为 0xEF4017） */
uint32_t bsp_w25q64_read_id(void);

bool bsp_w25q64_is_busy(void);
int  bsp_w25q64_read(uint32_t addr, uint8_t *buf, uint32_t len);
int  bsp_w25q64_write(uint32_t addr, const uint8_t *data, uint32_t len); /* 不擦，按页拆 */
int  bsp_w25q64_erase_sector(uint32_t addr);                              /* 4 KB */
int  bsp_w25q64_erase(uint32_t addr, uint32_t len);                       /* 按扇区循环擦 */

#endif // BSP_W25Q64_H
