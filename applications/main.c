#include <bap.h>
extern struct rt_mailbox g_sensor_mb;

int main(void)
{
    adc_service_init();  /* 启动 ADC 线程，会往 g_sensor_mb 里塞数据 */
    net_service_init();
    ui_init();           /* 初始化 LCD 并画初始 UI */

    /* 如果你有网络线程，在那边网络状态变化时调用 ui_update_net_status() */

    while (1)
    {
        struct adc_sensor_data *data = RT_NULL;
              if (rt_mb_recv(&g_sensor_mb, (rt_ubase_t *)&data, RT_WAITING_FOREVER) == RT_EOK)
              {
                  /* 更新本地 UI（调试用） */
                  ui_update_adc(data->light, data->temperature);
    }
}
