/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-17     llwxy       the first version
 */
#include <rtthread.h>
#include "adc_service.h"
#define SAMPLE_PERIOD_MS 1000
static rt_ubase_t sensor_mb_pool[8];
struct rt_mailbox g_sensor_mb;

static void adc_sensor_thread_entry(void *parameter)
{
    struct adc_sensor_data sensor_data;
    rk_saradc *sar = saradc_init();  // 初始化 ADC

    if (!sar)
    {
        rt_kprintf("ADC initialization failed!\n");
        return;
    }

    while (1)
    {
        // 采集光照数据
        saradc_start_channel(sar, ADC_CHANNEL_LIGHT);
        saradc_read(sar, ADC_CHANNEL_LIGHT, &sensor_data.light_raw);
        sensor_data.light = (sensor_data.light_raw * 3.3) / 1024.0;  // 假设 3.3V 对应 ADC 最大值 1024

        // 采集温度数据
        saradc_start_channel(sar, ADC_CHANNEL_TEMP);
        saradc_read(sar, ADC_CHANNEL_TEMP, &sensor_data.temp_raw);
        sensor_data.temperature = (sensor_data.temp_raw * 3.3) / 1024.0;  // 转换公式

        // 将采集到的数据发送到邮箱
        rt_mb_send(&g_sensor_mb, (rt_ubase_t)&sensor_data);

        rt_thread_mdelay(SAMPLE_PERIOD_MS);  // 等待一秒再采
    }
}

rt_err_t adc_service_init(void)
{
    static rt_ubase_t sensor_mb_pool[8];  // 邮箱池
    rt_mb_init(&g_sensor_mb, "adc_mb", sensor_mb_pool, sizeof(sensor_mb_pool) / sizeof(rt_ubase_t), RT_IPC_FLAG_FIFO);

    // 创建采集线程
    rt_thread_t tid = rt_thread_create("t_adc", adc_sensor_thread_entry, RT_NULL, 2048, 12, 10);
    if (tid == RT_NULL)
    {
        rt_kprintf("Failed to create ADC thread!\n");
        return -RT_ERROR;
    }

    rt_thread_startup(tid);  // 启动线程
    return RT_EOK;
}
