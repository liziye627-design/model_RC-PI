/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-17     llwxy       the first version
 */
/* adc_service.h */
#ifndef __ADC_SERVICE_H__
#define __ADC_SERVICE_H__

#include <rtthread.h>
#include "drv_saradc.h"  // 包含你的 SARADC 驱动

#define ADC_CHANNEL_LIGHT   2    // 假设通道 2 对应光照
#define ADC_CHANNEL_TEMP    3    // 假设通道 3 对应温度传感器

struct adc_sensor_data
{
    rt_uint16_t light_raw;  // 光照原始值
    rt_uint16_t temp_raw;   // 温度原始值
    float light;            // 转换后的光照值
    float temperature;      // 转换后的温度值
};

extern struct rt_mailbox g_sensor_mb;  // 用邮箱通信
rt_err_t adc_service_init(void);        // 初始化服务

#endif /* __ADC_SERVICE_H__ */
