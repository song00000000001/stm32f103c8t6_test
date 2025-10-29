#include "BLE.h"
#include "string.h"
#include "breathing_led.h"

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

//约定发送字符串格式如下
//"SL+1000.0000E"
//"0123456789012"
float BLE_Parse_led()
{
	uint8_t buf[uart1_buf_size];
	memcpy(buf,uart1_buf,uart1_buf_size);
  if(buf[0] != 'S' || buf[1] != 'L' || buf[7] != '.' || buf[12] != 'E' ) 
			return 0;
	
	float val = 
							(buf[3] - '0') *1000 +
							(buf[4] - '0') *100+
							(buf[5] - '0') *10 +
							(buf[6] - '0') +
							(buf[8] - '0') *0.1f +
							(buf[9] - '0') *0.01f +
							(buf[10] - '0') *0.001f +
							(buf[11] - '0') *0.0001f;
	
	if(buf[2] == '+')
		val = val;
	else if(buf[2] == '-')
		val = -val;
	else
		return 0;
	
	return val;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
   if ( huart->Instance== USART1)
   {
        if (uart1_buf[0] == 'S')
        {
						//业务逻辑
						uint16_t freq=BLE_Parse_led();//输入1~100,数字越大变化越快
						//限幅
						if(freq<1) //最低频率,其实可以设0.0001f~100,但是那样算出来的周期就太长了,故不需要如此
							freq=1;//加小值以防除以0错误
						if(freq>100) //最高频率,下面计算时记得改
							freq=100;
						led_cycle=(uint16_t) (100/ freq);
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
 //vofa+´®¿ڴ򓡍
        float tmp;
        uint8_t tail=16;
             
        if( 0&&ANGLE_PID){// && tim5_count>=4 ){				                              
            tmp = (float)(pid_angle_x.now);
            memcpy(&ble_txBuffer[0], &tmp, 4);

            tmp = (float)(pid_angle_x.target);
            memcpy(&ble_txBuffer[4], &tmp, 4);                                            
        
            tmp = (float)(wit_data.yaw);
            memcpy(&ble_txBuffer[8], &tmp, 4);

            tmp = (float)(pid_angle_x.output);
            memcpy(&ble_txBuffer[12], &tmp, 4);

            //̭¼Ӗ¡β 0x00, 0x00, 0x80, 0x7F
            ble_txBuffer[tail] = 0x00;
            ble_txBuffer[tail+1] = 0x00;
            ble_txBuffer[tail+2] = 0x80;
            ble_txBuffer[tail+3] = 0x7F;

            BLE_print(ble_txBuffer, tail+4);
            
            //tim5_count=0;
        }
*/

