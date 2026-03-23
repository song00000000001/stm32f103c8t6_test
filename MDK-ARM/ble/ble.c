#include "BLE.h"

#include "string.h"
#include <stdarg.h>
#include "stdio.h"

uint8_t  uart1_buf[uart1_buf_size];//串口接收缓冲区
uint8_t  test_buf[]="speed test\n";//串口发送测试字符串

void ble_Init(void)
{
	HAL_UART_Transmit_DMA(ble_uart, test_buf, sizeof(test_buf)); //串口发送测试字符串
}

void ble_print(uint8_t* buf,uint16_t len)
{
#if 0
	HAL_UART_Transmit(ble_uart,(uint8_t *) buf, len, 100);
#else
	if(HAL_UART_Transmit_DMA( ble_uart, (uint8_t *) buf,len)==HAL_OK)
		return;
    //else    
        //HAL_UART_Transmit(ble_uart,(uint8_t *) buf, len, 100);//如果DMA发送失败，使用普通方式发送
#endif

}

char  ble_txBuffer[BLE_TX_BUF_LEN];

void my_printf(const char *format, ...)
{

    va_list args;
    va_start(args, format);

    int len = vsnprintf(ble_txBuffer, BLE_TX_BUF_LEN, format, args);
    if (len > 0 && len < BLE_TX_BUF_LEN)
    {
      ble_print((uint8_t *)ble_txBuffer,len);
    }

    va_end(args);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
   if ( huart->Instance== USART1)
   {
        
        //处理完数据后，必须重新开启下一次接收
        HAL_UART_Receive_IT(&huart1, uart1_buf, uart1_buf_size);
   }
}


/*
// 【新增】错误回调函数
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        // 判断是否是 Overrun Error
        if (HAL_UART_GetError(huart) & HAL_UART_ERROR_ORE)
        {
            // ORE 错误发生后，HAL库会自动停止接收。
            // 我们需要在这里手动清除ORE标志位，并重新启动接收。
            
            // F1系列HAL库的ORE标志位需要先读SR再读DR来清除
            __HAL_UART_CLEAR_OREFLAG(huart);
            
            // 重新开启接收
            // 注意：这里不能用 Abort 函数，因为它会触发另一次ErrorCallback导致死循环
            // 最稳妥的方式是直接重新调用接收函数
            HAL_UART_Receive_IT(&huart1, uart1_buf, uart1_buf_size);
        }
    }
}

*/

