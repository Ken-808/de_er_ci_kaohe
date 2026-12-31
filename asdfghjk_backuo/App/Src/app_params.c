//
// app_params.c —— 7.5 串口参数管理：命令解析 + EasyFlash ENV 读写 PID 参数
//
// 串口命令（USART1，'!' 或换行结尾）：
//   help | list | get <key> | set <key> <value> | del <key> | default
// 可管的 key：kp/ki/kd（速度环）、akp/aki/akd（角度环）
//

#include "app_params.h"
#include "easyflash.h"
#include "bsp_config.h"      /* BUZZER_BEEP_DUTY / BUZZER_BEEP_MS */
#include "bsp_uart.h"        /* usart_tx_t / UART1_TX_SIZE */
#include "bsp_buzzer.h"      /* 蜂鸣器（OK 提示音） */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

typedef struct
{
    const char *name;       /* 命令里用的名字 / ENV 的 key */
    float      *value;      /* 运行时参数地址（改完立即生效） */
} param_item_t;

static param_item_t param_table[] =
{
    {"kp",  NULL},
    {"ki",  NULL},
    {"kd",  NULL},
    {"akp", NULL},
    {"aki", NULL},
    {"akd", NULL},
};
#define PARAM_CNT  (sizeof(param_table) / sizeof(param_table[0]))

static QueueHandle_t tx_queue = NULL;

/* 注册要管理的 PID 参数 + 回复用的发送队列 */
void app_params_init(pid_t *speed_pid, pid_t *angle_pid, QueueHandle_t queue)
{
    tx_queue = queue;

    if (speed_pid != NULL)
    {
        param_table[0].value = &speed_pid->Kp;
        param_table[1].value = &speed_pid->Ki;
        param_table[2].value = &speed_pid->Kd;
    }
    if (angle_pid != NULL)
    {
        param_table[3].value = &angle_pid->Kp;
        param_table[4].value = &angle_pid->Ki;
        param_table[5].value = &angle_pid->Kd;
    }
}

static const param_item_t *param_find(const char *name)
{
    for (uint32_t i = 0; i < PARAM_CNT; i++)
        if (strcmp(param_table[i].name, name) == 0) return &param_table[i];
    return NULL;
}

/* 往发送队列塞一行回复（和别的打印走同一条路）；
   OK 开头的回复会蜂鸣器响一声 */
void app_params_reply(const char *fmt, ...)
{
    usart_tx_t msg;
    va_list ap;

    if (tx_queue == NULL) return;

    va_start(ap, fmt);
    int n = vsnprintf((char *)msg.data, UART1_TX_SIZE, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n > UART1_TX_SIZE - 1) n = UART1_TX_SIZE - 1;
    msg.len = (uint16_t)n;
    (void)xQueueSend(tx_queue, &msg, 0);

    /* 回复是 “OK...” → 蜂鸣器提示一声（时长/占空比见 bsp_config.h） */
    if (msg.data[0] == 'O' && msg.data[1] == 'K')
    {
        bsp_buzzer_beep(BUZZER_BEEP_DUTY, BUZZER_BEEP_MS);
    }
}

/* 上电：把 ENV 里存的参数读回运行时 */
void app_params_load(void)
{
    char buf[24];
    size_t len;

    for (uint32_t i = 0; i < PARAM_CNT; i++)
    {
        if (param_table[i].value == NULL) continue;
        len = 0;
        if (ef_get_env_blob(param_table[i].name, buf, sizeof(buf) - 1, &len) > 0)
        {
            buf[len] = '\0';
            *param_table[i].value = (float)atof(buf);
        }
    }
}

/* 串口命令处理：
     help                    用法
     list                    列出所有参数（从 ENV 读）
     get <key>               读一个参数
     set <key> <value>       改参数：立即生效 + 写进 EasyFlash
     del <key>               删掉 ENV 里的 key（运行时值不变）
     default                 恢复默认 ENV（清空后重建）
   返回 “OK...” 时蜂鸣器会响一声（0.2s）做提示音；
   不认识的命令直接忽略。
   本函数是弱函数：想换命令协议，自己写一个同名 app_cmd_handle() 覆盖即可（可用 app_params_reply 回复） */
__weak void app_cmd_handle(char *line)
{
    char key[24], val[24];

    if (line[0] == '\0') return;

    if (strcmp(line, "help") == 0)
    {
        app_params_reply("help|list|get <k>|set <k> <v>|del <k>|default\n");
    }
    else if (strcmp(line, "list") == 0)
    {
        for (uint32_t i = 0; i < PARAM_CNT; i++)
        {
            char *v = ef_get_env(param_table[i].name);
            app_params_reply("%s=%s\n", param_table[i].name, v ? v : "-");
        }
    }
    else if (strncmp(line, "get ", 4) == 0 && sscanf(line + 4, "%23s", key) == 1)
    {
        if (param_find(key) == NULL) { app_params_reply("ERR no key %s\n", key); return; }
        char *v = ef_get_env(key);
        app_params_reply("%s=%s\n", key, v ? v : "-");
    }
    else if (strncmp(line, "set ", 4) == 0 && sscanf(line + 4, "%23s %23s", key, val) == 2)
    {
        const param_item_t *p = param_find(key);
        if (p == NULL || p->value == NULL) { app_params_reply("ERR no key %s\n", key); return; }

        EfErrCode r = ef_set_env(key, val);        /* NG 模式下 set 就是立即写 Flash */
        if (r == EF_NO_ERR)
        {
            *p->value = (float)atof(val);          /* 立即生效 */
            app_params_reply("OK %s=%s\n", key, val);
        }
        else
        {
            app_params_reply("ERR set %s ret=%d\n", key, (int)r);
        }
    }
    else if (strncmp(line, "del ", 4) == 0 && sscanf(line + 4, "%23s", key) == 1)
    {
        EfErrCode r = ef_del_env(key);
        if (r == EF_NO_ERR) app_params_reply("OK del %s\n", key);
        else app_params_reply("ERR del %s ret=%d\n", key, (int)r);
    }
    else if (strcmp(line, "default") == 0)
    {
        ef_env_set_default();        /* 清空 ENV 区并写回默认 ENV */
        ef_load_env();               /* 重新扫描，让内存里的 ENV 缓存跟上 */
        app_params_load();           /* 重新应用到运行时 */
        app_params_reply("OK default\n");
    }
    else
    {
        /* 不认识的命令：忽略（想加命令就覆盖 app_cmd_handle） */
    }
}
