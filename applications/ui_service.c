/**
 * 简单 UI 服务实现：
 *  - 在 LCD 顶部画标题栏
 *  - 中间区域显示 ADC 两个通道的条形图
 *  - 右上角显示网络状态指示灯
 */

#include <rtthread.h>
#include <rtdevice.h>
#include <stdio.h>
#include <string.h>

#include "ui_service.h"

#define LOG_TAG "ui"
#define LOG_LVL LOG_LVL_INFO
#include <rtdbg.h>

static rt_device_t lcd_dev = RT_NULL;
static struct rt_device_graphic_info lcd_info;

static rt_mutex_t lcd_lock = RT_NULL;

/* 简单的 RGB565 颜色宏 */
#define RGB565(r,g,b)  (rt_uint16_t)((((r) & 0x1F) << 11) | (((g) & 0x3F) << 5) | ((b) & 0x1F))

#define COLOR_BLACK    RGB565(0, 0, 0)
#define COLOR_WHITE    RGB565(31, 63, 31)
#define COLOR_RED      RGB565(31, 0, 0)
#define COLOR_GREEN    RGB565(0, 63, 0)
#define COLOR_BLUE     RGB565(0, 0, 31)
#define COLOR_YELLOW   RGB565(31, 63, 0)
#define COLOR_GRAY     RGB565(10, 20, 10)

/* 顶部标题栏高度 */
#define UI_TITLE_BAR_H   40

/* 内部工具：画矩形，(x,y) ~ (x+w-1, y+h-1) */
static void lcd_fill_rect(int x, int y, int w, int h, rt_uint16_t color)
{
    if (lcd_dev == RT_NULL || lcd_info.framebuffer == RT_NULL)
        return;

    /* 简单的边界裁剪 */
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > (int)lcd_info.width)  w = lcd_info.width  - x;
    if (y + h > (int)lcd_info.height) h = lcd_info.height - y;
    if (w <= 0 || h <= 0) return;

    rt_uint16_t *fb = (rt_uint16_t *)lcd_info.framebuffer;
    int xx, yy;

    for (yy = 0; yy < h; yy++)
    {
        rt_uint16_t *line = fb + (y + yy) * lcd_info.width + x;
        for (xx = 0; xx < w; xx++)
        {
            line[xx] = color;
        }
    }
}

/* 内部工具：清屏 */
static void lcd_clear(rt_uint16_t color)
{
    lcd_fill_rect(0, 0, lcd_info.width, lcd_info.height, color);
}

/* 内部工具：画一个简单的“水平条形图” */
static void lcd_draw_hbar(int x, int y, int w, int h,
                          float value, float min, float max,
                          rt_uint16_t fg, rt_uint16_t bg)
{
    if (value < min) value = min;
    if (value > max) value = max;
    float percent = (max - min) > 0.0001f ? (value - min) / (max - min) : 0.0f;

    int filled_w = (int)(w * percent);

    /* 背景 */
    lcd_fill_rect(x, y, w, h, bg);
    /* 前景 */
    if (filled_w > 0)
        lcd_fill_rect(x, y, filled_w, h, fg);
}

/* 内部工具：根据网络状态画指示灯 */
static void lcd_draw_net_led(int connected)
{
    int size = 20;
    int margin = 10;
    int x = lcd_info.width - size - margin;
    int y = margin;

    rt_uint16_t color = connected ? COLOR_GREEN : COLOR_RED;
    lcd_fill_rect(x, y, size, size, color);
}

/* 如果驱动支持矩形更新，可以在这里调用一下 */
static void lcd_flush_all(void)
{
#ifdef RTGRAPHIC_CTRL_RECT_UPDATE
    struct rt_device_rect_info rect =
    {
        .x = 0,
        .y = 0,
        .width  = lcd_info.width,
        .height = lcd_info.height,
    };
    rt_device_control(lcd_dev, RTGRAPHIC_CTRL_RECT_UPDATE, &rect);
#endif
}

/*===================== 对外接口实现 =====================*/

void ui_init(void)
{
    if (lcd_lock == RT_NULL)
    {
        lcd_lock = rt_mutex_create("lcd_lock", RT_IPC_FLAG_PRIO);
    }

    lcd_dev = rt_device_find("lcd");   /* 如是 lcd0 就改成 "lcd0" */
    if (lcd_dev == RT_NULL)
    {
        LOG_E("cannot find lcd device!");
        return;
    }

    if (rt_device_open(lcd_dev, RT_DEVICE_OFLAG_RDWR) != RT_EOK)
    {
        LOG_E("open lcd failed!");
        return;
    }

    if (rt_device_control(lcd_dev, RTGRAPHIC_CTRL_GET_INFO, &lcd_info) != RT_EOK)
    {
        LOG_E("get lcd info failed!");
        return;
    }

    LOG_I("lcd: %dx%d, pixfmt=%d, fb=0x%08x",
          lcd_info.width, lcd_info.height, lcd_info.pixel_format,
          (rt_ubase_t)lcd_info.framebuffer);

    if (lcd_info.pixel_format != RTGRAPHIC_PIXEL_FORMAT_RGB565)
    {
        LOG_W("pixel_format=%d != RGB565, drawing code may need change!",
              lcd_info.pixel_format);
    }

    rt_mutex_take(lcd_lock, RT_WAITING_FOREVER);

    /* 背景填充为黑色 */
    lcd_clear(COLOR_BLACK);

    /* 顶部标题栏 */
    lcd_fill_rect(0, 0, lcd_info.width, UI_TITLE_BAR_H, COLOR_BLUE);

    /* 简单画两条分隔线 */
    lcd_fill_rect(0, UI_TITLE_BAR_H, lcd_info.width, 2, COLOR_GRAY);

    /* 预留 ADC 显示区域为灰底 */
    lcd_fill_rect(0, UI_TITLE_BAR_H + 2,
                  lcd_info.width, lcd_info.height - UI_TITLE_BAR_H - 2,
                  RGB565(3, 6, 3));

    /* 初始网络状态灯：未连接（红） */
    lcd_draw_net_led(0);

    lcd_flush_all();
    rt_mutex_release(lcd_lock);
}

/* 简单示例：light/temperature 分别在中间区域画两条条形图 */
void ui_update_adc(float light, float temperature)
{
    if (lcd_dev == RT_NULL || lcd_info.framebuffer == RT_NULL)
        return;

    int area_x = 10;
    int area_y = UI_TITLE_BAR_H + 10;
    int area_w = lcd_info.width - 20;
    int bar_h  = 30;
    int gap    = 20;

    /* 假设电压范围 0~3.3V，可根据你的实际 ADC 标定改 */
    float v_min = 0.0f;
    float v_max = 3.3f;

    rt_mutex_take(lcd_lock, RT_WAITING_FOREVER);

    /* 光照条形图（黄色） */
    lcd_draw_hbar(area_x, area_y, area_w, bar_h,
                  light, v_min, v_max, COLOR_YELLOW, COLOR_BLACK);

    /* 温度条形图（绿色） */
    lcd_draw_hbar(area_x, area_y + bar_h + gap, area_w, bar_h,
                  temperature, v_min, v_max, COLOR_GREEN, COLOR_BLACK);

    lcd_flush_all();
    rt_mutex_release(lcd_lock);
}

/* 网络状态更新：右上角小方块红/绿 */
void ui_update_net_status(int connected)
{
    if (lcd_dev == RT_NULL || lcd_info.framebuffer == RT_NULL)
        return;

    rt_mutex_take(lcd_lock, RT_WAITING_FOREVER);
    lcd_draw_net_led(connected ? 1 : 0);
    lcd_flush_all();
    rt_mutex_release(lcd_lock);
}
