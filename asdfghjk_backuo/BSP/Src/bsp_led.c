//
// bsp_led.c —— WS2812（SPI6）
// 由旧工程 245rmb 的 ws2812.c 反汇编恢复（245yuan.elf 的 caulate_spi6_buf_dma / v_taskspi6）
//

#include "bsp_led.h"
#include "bsp_config.h"               /* LED_BRIGHTNESS、SPI6_TX_SIZE */
#include "bsp_dma.h"                  /* spi6_tx_buf[SPI6_TX_SIZE]、SPI6_TX_SIZE */
#include "spi.h"                      /* hspi6 */
#include <string.h>                   /* memset */
//deepseek直接去滚木工程的编译器里反汇编出来的
uint8_t spi6_color[3] = {0, 0, 0};    /* [0]=R [1]=G [2]=B */

/* WS2812 数据按 GRB 顺序；每一位用 3 个 SPI 位编码：0 = 100，1 = 110。
   24 位 × 3 = 72 位 = 9 字节 */
void caulate_spi6_buf_dma(uint8_t *color)
{
    memset(spi6_tx_buf, 0, SPI6_TX_SIZE);

    uint8_t grb[3] = { color[1], color[0], color[2] };   /* G, R, B */
    uint16_t bit = 0;                                    /* SPI 位序号 */

    for (uint8_t ch = 0; ch < 3; ch++)
    {
        for (int8_t b = 7; b >= 0; b--)
        {
            uint8_t one = (uint8_t)((grb[ch] >> b) & 1);

            spi6_tx_buf[bit >> 3] |= (uint8_t)(0x80 >> (bit & 7));   /* 首位固定为 1 */
            bit++;
            if (one)
                spi6_tx_buf[bit >> 3] |= (uint8_t)(0x80 >> (bit & 7));   /* 数据 1 → 110 */
            bit += 2;                                                /* 总共推进 3 位 */
        }
    }
}

/* 旧工程 v_taskspi6 里是：caulate_spi6_buf_dma(spi6_color) + HAL_SPI_Transmit_DMA(&hspi6, ..., 9) */
void bsp_led_show(void)
{
    caulate_spi6_buf_dma(spi6_color);
    HAL_SPI_Transmit_DMA(&hspi6, spi6_tx_buf, SPI6_TX_SIZE);
}

void bsp_led_set(uint8_t r, uint8_t g, uint8_t b)
{
    /* 亮度系数在 bsp_config.h：LED_BRIGHTNESS（0.0 ~ 1.0） */
    spi6_color[0] = (uint8_t)(r * LED_BRIGHTNESS);
    spi6_color[1] = (uint8_t)(g * LED_BRIGHTNESS);
    spi6_color[2] = (uint8_t)(b * LED_BRIGHTNESS);
    bsp_led_show();
}
