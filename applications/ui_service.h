/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-18     llwxy       the first version
 */
#ifndef APPLICATIONS_UI_SERVICE_H_
#define APPLICATIONS_UI_SERVICE_H_

#include <rtthread.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * UI 服务初始化：
 *  - 打开 LCD 设备
 *  - 读出分辨率/像素格式/帧缓冲地址
 *  - 清屏并画初始界面
 */
void ui_init(void);

/**
 * 更新 ADC 显示：
 *  - light：光照电压（单位 V）
 *  - temperature：温度电压（单位 V）
 *  这里只是简单画两条条形图 + 数字，如果不想显示可留空实现
 */
void ui_update_adc(float light, float temperature);

/**
 * 更新网络状态显示：
 *  - connected = 0：未联网，画红色小圆点
 *  - connected = 1：已联网，画绿色小圆点
 */
void ui_update_net_status(int connected);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATIONS_UI_SERVICE_H_ */
