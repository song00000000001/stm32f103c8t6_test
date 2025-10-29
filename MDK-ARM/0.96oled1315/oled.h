#ifndef __OLED_H
#define __OLED_H 

#include "main.h"

//---------------###用户配置选项--------------
#define OLED_INTERFACE 2    //###协议选择 /1:SPI,/2:I2C,/3:模拟SPI,/4:模拟I2C

#if OLED_INTERFACE == 1 
    #include "spi.h"
    #define oled_spi hspi2           //###选择spi
    #define OLED_RES_Pin GPIO_PIN_15 //###修改GPIO
    #define OLED_RES_GPIO_Port GPIOC
    #define OLED_DC_Pin GPIO_PIN_0
    #define OLED_DC_GPIO_Port GPIOC
    #define OLED_RES_Clr()  HAL_GPIO_WritePin(OLED_RES_GPIO_Port,OLED_RES_Pin, GPIO_PIN_RESET)
    #define OLED_RES_Set()  HAL_GPIO_WritePin(OLED_RES_GPIO_Port,OLED_RES_Pin, GPIO_PIN_SET)
    #define OLED_DC_Clr()   HAL_GPIO_WritePin(OLED_DC_GPIO_Port,OLED_DC_Pin, GPIO_PIN_RESET)
    #define OLED_DC_Set()   HAL_GPIO_WritePin(OLED_DC_GPIO_Port,OLED_DC_Pin, GPIO_PIN_SET)

    
#elif  OLED_INTERFACE == 2
    #include "i2c.h"
    #define oled_i2c hi2c1          //###选择i2c
    #define OLED_I2C_ADDR 0x78      // I2C设备地址
         
#elif  OLED_INTERFACE == 3
    #define OLED_SCL_Pin GPIO_PIN_13 //###修改GPIO
    #define OLED_SCL_GPIO_Port GPIOC
    #define OLED_SDA_Pin GPIO_PIN_14
    #define OLED_SDA_GPIO_Port GPIOC
    #define OLED_RES_Pin GPIO_PIN_15
    #define OLED_RES_GPIO_Port GPIOC
    #define OLED_DC_Pin GPIO_PIN_0
    #define OLED_DC_GPIO_Port GPIOC
     
    #define OLED_SCL_Clr()  HAL_GPIO_WritePin(OLED_SCL_GPIO_Port,OLED_SCL_Pin, GPIO_PIN_RESET)
    #define OLED_SCL_Set()  HAL_GPIO_WritePin(OLED_SCL_GPIO_Port,OLED_SCL_Pin, GPIO_PIN_SET)
    #define OLED_SDA_Clr()  HAL_GPIO_WritePin(OLED_SDA_GPIO_Port,OLED_SDA_Pin, GPIO_PIN_RESET)
    #define OLED_SDA_Set()  HAL_GPIO_WritePin(OLED_SDA_GPIO_Port,OLED_SDA_Pin, GPIO_PIN_SET)
    #define OLED_RES_Clr()  HAL_GPIO_WritePin(OLED_RES_GPIO_Port,OLED_RES_Pin, GPIO_PIN_RESET)
    #define OLED_RES_Set()  HAL_GPIO_WritePin(OLED_RES_GPIO_Port,OLED_RES_Pin, GPIO_PIN_SET)
    #define OLED_DC_Clr()   HAL_GPIO_WritePin(OLED_DC_GPIO_Port,OLED_DC_Pin, GPIO_PIN_RESET)
    #define OLED_DC_Set()   HAL_GPIO_WritePin(OLED_DC_GPIO_Port,OLED_DC_Pin, GPIO_PIN_SET)

    
#else
    void OLED_I2C_Delay(void);
    void OLED_I2C_Start(void);
    void OLED_I2C_Stop(void);
    void OLED_I2C_WaitAck(void);
    void OLED_I2C_Send_Byte(uint8_t dat);
    #define OLED_SCL_Pin GPIO_PIN_13  //###修改GPIO
    #define OLED_SCL_GPIO_Port GPIOC
    #define OLED_SDA_Pin GPIO_PIN_14
    #define OLED_SDA_GPIO_Port GPIOC

    #define OLED_SCL_Clr() HAL_GPIO_WritePin(OLED_SCL_GPIO_Port,OLED_SCL_Pin, GPIO_PIN_RESET)
    #define OLED_SCL_Set() HAL_GPIO_WritePin(OLED_SCL_GPIO_Port,OLED_SCL_Pin, GPIO_PIN_SET)
    #define OLED_SDA_Clr() HAL_GPIO_WritePin(OLED_SDA_GPIO_Port,OLED_SDA_Pin, GPIO_PIN_RESET)
    #define OLED_SDA_Set() HAL_GPIO_WritePin(OLED_SDA_GPIO_Port,OLED_SDA_Pin, GPIO_PIN_SET)

#endif



//-----------------OLED操作定义----------------
#define OLED_CMD  0	//写命令
#define OLED_DATA 1 //写数据

/*-------------------------------------------
 * OLED 基础控制函数
 *-----------------------------------------*/
void OLED_Init(void);
void OLED_Refresh(void);
void OLED_WR_Byte(uint8_t dat, uint8_t mode); // 向OLED写入一个字节数据mode: 0-命令 1-数据

void OLED_ColorTurn(uint8_t i); // 颜色反转控制 (0:正常显示 1:反色显示)
void OLED_DisplayTurn(uint8_t i);// 屏幕显示方向控制 (0:正常方向 1:旋转180度)
void OLED_DisPlay_On(void);
void OLED_DisPlay_Off(void);
void OLED_Clear(void);


/*-------------------------------------------
 * 图形绘制函数
 *-----------------------------------------*/
void OLED_DrawPoint(uint8_t x, uint8_t y,  uint8_t mode);
void OLED_DrawLine(uint8_t x1,uint8_t y1,uint8_t x2,uint8_t y2,uint8_t mode);
void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t r);

/*-------------------------------------------
 * 字符和文本显示函数
 *-----------------------------------------*/
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode);
void OLED_ShowString(uint8_t x, uint8_t y, const uint8_t *p, uint8_t size, uint8_t mode);
void OLED_ShowNum(uint8_t x,uint8_t y,uint32_t num,uint8_t len,uint8_t size1,uint8_t mode);
void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t len, uint8_t decimals, uint8_t size1, uint8_t mode);
void OLED_ShowCharWithDot(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode);
void OLED_ShowBinWithPrefix(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
void OLED_ShowHexWithPrefix(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
void OLED_ShowHex(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
void OLED_ShowBin(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);

/*-------------------------------------------
 * 调试和测试函数
 *-----------------------------------------*/
void oled_debug_interrupt(const uint8_t *p, float x); // 调试中断信息显示
void OLED_ShowPicture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[], uint8_t mode);
void OLED_Test(void);//填充测试
void fps(void);

extern uint8_t oled_buffer[32];
#endif

