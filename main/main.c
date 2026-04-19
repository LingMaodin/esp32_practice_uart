#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/uart.h"

static const uart_port_t uart_num=UART_NUM_2;//使用UART2
static QueueHandle_t uart_queue_hdl=NULL;//UART数据队列句柄(传递数据)

static void uart_init()
{
    const int uart_buffer_size=(1024 * 2);//缓冲区大小
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_2,uart_buffer_size,0,0,NULL,0));//不需要发送缓冲区(节省ram,阻塞运行),不需要UART事件队列
    uart_config_t uart_cfg={
        .baud_rate=9600,//波特率
        .data_bits=UART_DATA_8_BITS,//数据位
        .parity=UART_PARITY_DISABLE,//奇偶校验
        .stop_bits=UART_STOP_BITS_1,//停止位
        .flow_ctrl=UART_HW_FLOWCTRL_DISABLE,//流控模式
        .source_clk=UART_SCLK_DEFAULT,//时钟源
    };
    ESP_ERROR_CHECK(uart_param_config(uart_num,&uart_cfg));//配置UART参数
    ESP_ERROR_CHECK(uart_set_pin(uart_num,9,10,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE));//TX:9 RX:10
    return;
}

static void uart_write_task(void *pvParameters)//UART发送任务
{
    char str_temp[24];//接收数据的临时变量
    while (1)
    {
        if (xQueueReceive(uart_queue_hdl,str_temp,portMAX_DELAY))//从数据队列中接收数据,阻塞等待
        {
            uart_write_bytes(uart_num,(const char*)str_temp, strlen(str_temp));//将数据发送到UART
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

static void get_data_task(void *pvParameters)//获取数据任务(模拟数据产生)
{
    while (1)
    {
        char test_str[]="This is a test string.\n";
        xQueueSend(uart_queue_hdl,&test_str,portMAX_DELAY);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    uart_init();//初始化UART
    uart_queue_hdl=xQueueCreate(5,sizeof(char)*24);//创建UART数据队列,队列长度为5,每个元素大小为24个char
    xTaskCreate(uart_write_task,"uart_write_task",1024,NULL,2,NULL);//创建UART发送任务
    xTaskCreate(get_data_task,"get_data_task",1024,NULL,2,NULL);//创建获取数据任务
}
