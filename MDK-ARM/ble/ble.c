#include "BLE.h"

uint8_t  uart1_buf[uart1_buf_size];//串口接收缓冲区
uint8_t  test_buf[]="hello world\n";//串口发送测试字符串

void ble_Init(void)
{
	HAL_UART_Transmit(ble_uart, test_buf, sizeof(test_buf)/sizeof(uint8_t)-1, 100); //串口发送测试字符串
	if (HAL_UART_Receive_IT(ble_uart, uart1_buf, uart1_buf_size) != HAL_OK)//手动打开第一次串口接收,并**同时**检查状态。第二次会返回busy。
  {
    // 错误处理
		HAL_UART_Transmit(ble_uart,(uint8_t *) "uart1_error\n",12, 100); 
    Error_Handler();
  }
}

void ble_print(char* buf,uint16_t len)
{
	HAL_UART_Transmit(ble_uart,(uint8_t *) buf, len, 100);
}
/*
void BLE_ParsePID_pos(uint8_t *buf,struct pid_pos* pid)
{
		
    if(buf[0] != 'A' || buf[5] != '.' || buf[1] != 'p' || buf[1] != 'i' || buf[1] != 'd' || buf[1] != 't' ) 
			return;

    float val = (buf[3] - '0') * 10 +
                (buf[4] - '0') +
                (buf[6] - '0') * 0.1f +
                (buf[7] - '0') * 0.01f;

    val = (buf[2] == '-') ? -val : val;

    switch(buf[1])
    {
        case 'p':
            pid->Kp = val;
            break;
        case 'i':
            pid->Ki = val;
            break;
        case 'd':
            pid->Kd = val;
            break;
        case 't':
            pid->target = val;
            break;
        default:
            break;
    }
}

void BLE_ParsePID_inc(uint8_t *buf,struct pid_inc* pid)
{
	
    if(buf[0] != 'S' || buf[5] != '.' || buf[1] != 'p' || buf[1] != 'i' || buf[1] != 'd' || buf[1] != 't' ) 
			return;

    float val = (buf[3] - '0') * 10 +
                (buf[4] - '0') +
                (buf[6] - '0') * 0.1f +
                (buf[7] - '0') * 0.01f;

    val = (buf[2] == '-') ? -val : val;

    switch(buf[1])
    {
        case 'p':
            pid->Kp = val;
            break;
        case 'i':
            pid->Ki = val;
            break;
        case 'd':
            pid->Kd = val;
            break;
        case 't':
            pid->target = val;
            break;
        default:
            break;
    }
}
*/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
   if ( huart->Instance== USART1)
   {
        if (uart1_buf[0] == 'S')
        {
            //业务逻辑
            
        }
				HAL_UART_Transmit(&huart1, uart1_buf, uart1_buf_size, 100); //串口发送字符串
				//memset(uart1_buf, 0, uart1_buf_size);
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

