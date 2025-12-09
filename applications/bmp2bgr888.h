/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-21     llwxy       the first version
 */
#ifndef APPLICATIONS_BMP2BGR888_H_
#define APPLICATIONS_BMP2BGR888_H_
#include <rtthread.h>
rt_err_t bmp_extract_bgr888(const rt_uint8_t *bmp_data, rt_uint8_t *img_buffer);
#endif /* APPLICATIONS_BMP2BGR888_H_ */
