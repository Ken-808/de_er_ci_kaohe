//
// bsp_led.h —— WS2812（SPI6）
// 由旧工程 245rmb 的 ws2812.c 反汇编恢复：GRB 顺序，0→100 / 1→110，9 字节一条
//

#ifndef BSP_LED_H
#define BSP_LED_H

#include <stdint.h>

extern uint8_t spi6_color[3];                 /* [0]=R [1]=G [2]=B */

void caulate_spi6_buf_dma(uint8_t *color);    /* 旧工程同名编码函数：RGB → SPI6 的 9 字节 WS2812 波形 */
void bsp_led_show(void);                      /* 按当前 spi6_color 编码并 SPI6 DMA 发出 */
void bsp_led_set(uint8_t r, uint8_t g, uint8_t b);   /* 设颜色 + 发出 */

#endif // BSP_LED_H
