/* net_service.c
 *
 * 功能：
 *   - 使用 LwIP 的 BSD socket 接口，作为 TCP 客户端连接到 PC；
 *   - 从 g_sensor_mb 邮箱中接收指向 struct adc_sensor_data 的指针；
 *   - 将数据打包成 JSON 字符串；
 *   - 通过 send() 发送到 PC 上的服务器。
 */

#include <rtthread.h>
#include <rtdevice.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <arpa/inet.h>

#include "adc_service.h"
#include "net_service.h"

/* 服务器 IP 和端口，可根据实际情况修改 */
#define NET_SERVER_IP   "192.168.1.100"
#define NET_SERVER_PORT 5000

/*----------------- 全局 socket 句柄 -----------------*/
/* g_sock < 0 表示当前未连接服务器；>=0 表示已成功连接。 */
static int g_sock = -1;

/* 来自 ADC 服务的邮箱，在 adc_service.c 里定义 */
extern struct rt_mailbox g_sensor_mb;

/*----------------- 从 ADC 数据打包成 JSON 的函数 -----------------*/
/*
 *  JSON 格式大致为（每条数据一行）：
 *  {"type":"sensor","light_raw":123,"temp_raw":456,"light_v":0.123,"temp_v":0.456}
 */
static int pack_sensor_json(char *buf, rt_size_t buf_size,
                            const struct adc_sensor_data *d)
{
    return rt_snprintf(buf, buf_size,
                       "{"
                       "\"type\":\"sensor\","
                       "\"light_raw\":%u,"
                       "\"temp_raw\":%u,"
                       "\"light_v\":%.3f,"
                       "\"temp_v\":%.3f"
                       "}\n",
                       d->light_raw,
                       d->temp_raw,
                       d->light,
                       d->temperature);
}

/*----------------- 尝试连接到 PC 的 TCP 服务器 -----------------*/
static int net_try_connect(void)
{
    struct sockaddr_in server_addr;
    int sock;

    /* 创建一个 TCP socket */
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        rt_kprintf("[net] socket() create failed\n");
        return -1;
    }

    /* 填写服务器地址结构体 */
    rt_memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family      = AF_INET;
    server_addr.sin_port        = htons(NET_SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(NET_SERVER_IP);

    if (server_addr.sin_addr.s_addr == (in_addr_t)(-1))
    {
        rt_kprintf("[net] inet_addr(%s) failed\n", NET_SERVER_IP);
        closesocket(sock);
        return -1;
    }

    rt_kprintf("[net] connecting to %s:%d ...\n", NET_SERVER_IP, NET_SERVER_PORT);

    /* 尝试连接服务器 */
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        rt_kprintf("[net] connect failed\n");
        closesocket(sock);
        return -1;
    }

    rt_kprintf("[net] connected to server.\n");

    /* 记录到全局句柄中 */
    g_sock = sock;
    return 0;
}

/*----------------- 网络发送线程入口 -----------------*/
static void net_thread_entry(void *parameter)
{
    while (1)
    {
        /* 1. 如果还没连接上服务器，先尝试连接 */
        if (g_sock < 0)
        {
            if (net_try_connect() != 0)
            {
                /* 连接失败，等 2 秒再试 */
                rt_thread_mdelay(2000);
                continue;
            }
        }

        /* 2. 从 ADC 邮箱中接收一条数据指针 */
        struct adc_sensor_data *data = RT_NULL;
        rt_err_t result = rt_mb_recv(&g_sensor_mb,
                                     (rt_ubase_t *)&data,
                                     RT_WAITING_FOREVER);
        if (result != RT_EOK || data == RT_NULL)
        {
            /* 理论上不会走到这里，做个保护 */
            continue;
        }

        /* 3. 打包成 JSON 字符串 */
        char json_buf[128]; /* 存放 JSON 的缓冲区 */
        int json_len = pack_sensor_json(json_buf, sizeof(json_buf), data);
        if (json_len <= 0)
        {
            rt_kprintf("[net] pack json failed\n");
            continue;
        }

        /* 4. 通过 TCP 发送 JSON 字符串 */
        int sent = send(g_sock, json_buf, json_len, 0);
        if (sent <= 0)
        {
            /* send 返回 <= 0，说明连接出问题了，关闭 socket，等待重连 */
            rt_kprintf("[net] send err(%d), close socket and reconnect later\n", sent);
            closesocket(g_sock);
            g_sock = -1;
            continue;
        }

        /* 发送成功，发送频率由 ADC 采样线程决定，这里通常不需要额外延时 */
        /* rt_thread_mdelay(10); */
    }
}

/*----------------- 对外初始化函数 -----------------*/
rt_err_t net_service_init(void)
{
    rt_thread_t tid = rt_thread_create("t_net",
                                       net_thread_entry,
                                       RT_NULL,
                                       4096,
                                       13,   /* 优先级 */
                                       10);
    if (tid == RT_NULL)
    {
        rt_kprintf("[net] create thread failed\n");
        return -RT_ERROR;
    }

    rt_thread_startup(tid);
    rt_kprintf("[net] init ok\n");
    return RT_EOK;
}
