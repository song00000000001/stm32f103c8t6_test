#include "oled.h"
#include "main.h"
#include "oledfont.h"  	      
#include "math.h"

uint8_t OLED_GRAM[144][8];

uint8_t oled_buffer[32];

//OLED的初始化
void OLED_Init(void)
{
#if OLED_INTERFACE == 1

    // SPI接口
    OLED_RES_Clr();
    HAL_Delay(200);
    OLED_RES_Set();
#elif  OLED_INTERFACE == 2  // I2C接口
    HAL_Delay(200);
#elif  OLED_INTERFACE == 3  //模拟spi
    OLED_RES_Clr();
    HAL_Delay(200);
    OLED_RES_Set();
#else                       //模拟i2c
    HAL_Delay(200);
#endif
    
	OLED_WR_Byte(0xAE,OLED_CMD);//--turn off oled panel
	OLED_WR_Byte(0x00,OLED_CMD);//---set low column address
	OLED_WR_Byte(0x10,OLED_CMD);//---set high column address
	OLED_WR_Byte(0x40,OLED_CMD);//--set start line address  Set Mapping RAM Display Start Line (0x00~0x3F)
	OLED_WR_Byte(0x81,OLED_CMD);//--set contrast control register
	OLED_WR_Byte(0xCF,OLED_CMD);// Set SEG Output Current Brightness
	OLED_WR_Byte(0xA1,OLED_CMD);//--Set SEG/Column Mapping     0xa0左右反置 0xa1正常
	OLED_WR_Byte(0xC8,OLED_CMD);//Set COM/Row Scan Direction   0xc0上下反置 0xc8正常
	OLED_WR_Byte(0xA6,OLED_CMD);//--set normal display
	OLED_WR_Byte(0xA8,OLED_CMD);//--set multiplex ratio(1 to 64)
	OLED_WR_Byte(0x3f,OLED_CMD);//--1/64 duty
	OLED_WR_Byte(0xD3,OLED_CMD);//-set display offset	Shift Mapping RAM Counter (0x00~0x3F)
	OLED_WR_Byte(0x00,OLED_CMD);//-not offset
	OLED_WR_Byte(0xd5,OLED_CMD);//--set display clock divide ratio/oscillator frequency
	OLED_WR_Byte(0x80,OLED_CMD);//--set divide ratio, Set Clock as 100 Frames/Sec
	OLED_WR_Byte(0xD9,OLED_CMD);//--set pre-charge period
	OLED_WR_Byte(0xF1,OLED_CMD);//Set Pre-Charge as 15 Clocks & Discharge as 1 Clock
	OLED_WR_Byte(0xDA,OLED_CMD);//--set com pins hardware configuration
	OLED_WR_Byte(0x12,OLED_CMD);
	OLED_WR_Byte(0xDB,OLED_CMD);//--set vcomh
	OLED_WR_Byte(0x40,OLED_CMD);//Set VCOM Deselect Level
	OLED_WR_Byte(0x20,OLED_CMD);//-Set Page Addressing Mode (0x00/0x01/0x02)
	OLED_WR_Byte(0x02,OLED_CMD);//
	OLED_WR_Byte(0x8D,OLED_CMD);//--set Charge Pump enable/disable
	OLED_WR_Byte(0x14,OLED_CMD);//--set(0x10) disable
	OLED_WR_Byte(0xA4,OLED_CMD);// Disable Entire Display On (0xa4/0xa5)
	OLED_WR_Byte(0xA6,OLED_CMD);// Disable Inverse Display On (0xa6/a7) 
	OLED_Clear();
	OLED_WR_Byte(0xAF,OLED_CMD);
}

void OLED_WR_Byte(uint8_t dat,uint8_t mode)
{	
#if OLED_INTERFACE == 1  // SPI接口
    if(mode)
        OLED_DC_Set();
    else 
        OLED_DC_Clr();
    
    HAL_SPI_Transmit(&oled_spi, &dat, 1, 0X100);
    OLED_DC_Set();

#elif  OLED_INTERFACE == 2  // I2C接口
    uint8_t buffer[2];
    buffer[0] = mode ? 0x40 : 0x00; // 控制字节
    buffer[1] = dat;                // 数据/命令字节
    HAL_I2C_Master_Transmit(&oled_i2c, OLED_I2C_ADDR, buffer, 2, HAL_MAX_DELAY);

#elif  OLED_INTERFACE == 3  //模拟spi
    uint8_t i;			  
    if(mode)
        OLED_DC_Set();
    else 
        OLED_DC_Clr();		  
    for(i=0;i<8;i++)
    {			  
        OLED_SCL_Clr();
        if(dat&0x80)
            OLED_SDA_Set();
        else 
            OLED_SDA_Clr();
        OLED_SCL_Set();
        dat<<=1;   
    }				 		  
    OLED_DC_Set();
#else                       //模拟i2c
    OLED_I2C_Start();
    OLED_I2C_Send_Byte(0x78);
    OLED_I2C_WaitAck();
    if(mode){OLED_I2C_Send_Byte(0x40);}
    else{OLED_I2C_Send_Byte(0x00);}
    OLED_I2C_WaitAck();
    OLED_I2C_Send_Byte(dat);
    OLED_I2C_WaitAck();
    OLED_I2C_Stop();
 #endif  	  
}

#if OLED_INTERFACE == 4      //模拟i2c
   //延时
void OLED_I2C_Delay(void)
{
	uint8_t t=3;
	while(t--);
}

//起始信号
void OLED_I2C_Start(void)
{
	OLED_SDA_Set();
	OLED_SCL_Set();
	OLED_I2C_Delay();
	OLED_SDA_Clr();
	OLED_I2C_Delay();
	OLED_SCL_Clr();
	OLED_I2C_Delay();
}

//结束信号
void OLED_I2C_Stop(void)
{
	OLED_SDA_Clr();
	OLED_SCL_Set();
	OLED_I2C_Delay();
	OLED_SDA_Set();
}

//等待信号响应
void OLED_I2C_WaitAck(void) //测数据信号的电平
{
	OLED_SDA_Set();
	OLED_I2C_Delay();
	OLED_SCL_Set();
	OLED_I2C_Delay();
	OLED_SCL_Clr();
	OLED_I2C_Delay();
}

//写入一个字节
void OLED_I2C_Send_Byte(uint8_t dat)
{
	uint8_t i;
	for(i=0;i<8;i++)
	{
		if(dat&0x80)//将dat的8位从最高位依次写入
		{
			OLED_SDA_Set();
    }
		else
		{
			OLED_SDA_Clr();
    }
		OLED_I2C_Delay();
		OLED_SCL_Set();
		OLED_I2C_Delay();
		OLED_SCL_Clr();//将时钟信号设置为低电平
		dat<<=1;
  }
}
#endif 



//反显函数
void OLED_ColorTurn(uint8_t i)
{
	if(i==0)
		{
			OLED_WR_Byte(0xA6,OLED_CMD);//正常显示
		}
	if(i==1)
		{
			OLED_WR_Byte(0xA7,OLED_CMD);//反色显示
		}
}

//屏幕旋转180度
void OLED_DisplayTurn(uint8_t i)
{
	if(i==0)
		{
			OLED_WR_Byte(0xC8,OLED_CMD);//正常显示
			OLED_WR_Byte(0xA1,OLED_CMD);
		}
	if(i==1)
		{
			OLED_WR_Byte(0xC0,OLED_CMD);//反转显示
			OLED_WR_Byte(0xA0,OLED_CMD);
		}
}

//开启OLED显示 
void OLED_DisPlay_On(void)
{
	OLED_WR_Byte(0x8D,OLED_CMD);//电荷泵使能
	OLED_WR_Byte(0x14,OLED_CMD);//开启电荷泵
	OLED_WR_Byte(0xAF,OLED_CMD);//点亮屏幕
}

//关闭OLED显示 
void OLED_DisPlay_Off(void)
{
	OLED_WR_Byte(0x8D,OLED_CMD);//电荷泵使能
	OLED_WR_Byte(0x10,OLED_CMD);//关闭电荷泵
	OLED_WR_Byte(0xAE,OLED_CMD);//关闭屏幕
}

//更新显存到OLED	
void OLED_Refresh(void)
{
	uint8_t i,n;
	for(i=0;i<8;i++)
	{
	   OLED_WR_Byte(0xb0+i,OLED_CMD); //设置行起始地址
	   OLED_WR_Byte(0x00,OLED_CMD);   //设置低列起始地址
	   OLED_WR_Byte(0x10,OLED_CMD);   //设置高列起始地址
	   for(n=0;n<128;n++)
		 OLED_WR_Byte(OLED_GRAM[n][i],OLED_DATA);
  }
}
//清屏函数
void OLED_Clear()
{
	uint8_t i,n;
	for(i=0;i<8;i++)
	{
	   for(n=0;n<128;n++)
			{
			 OLED_GRAM[n][i]=0;//清除所有数据
			}
  }
	OLED_Refresh();//更新显示
}

//画点 
//x:0~127
//y:0~63
//t:1 填充 0,清空	
void OLED_DrawPoint(uint8_t x,uint8_t y,uint8_t t)
{
	uint8_t i,m,n;
	i=y/8;
	m=y%8;
	n=1<<m;
	if(t){OLED_GRAM[x][i]|=n;}
	else
	{
		OLED_GRAM[x][i]=~OLED_GRAM[x][i];
		OLED_GRAM[x][i]|=n;
		OLED_GRAM[x][i]=~OLED_GRAM[x][i];
	}
}

//画线
//x1,y1:起点坐标
//x2,y2:结束坐标
void OLED_DrawLine(uint8_t x1,uint8_t y1,uint8_t x2,uint8_t y2,uint8_t mode)
{
	uint16_t t; 
	int xerr=0,yerr=0,delta_x,delta_y,distance;
	int incx,incy,uRow,uCol;
	delta_x=x2-x1; //计算坐标增量 
	delta_y=y2-y1;
	uRow=x1;//画线起点坐标
	uCol=y1;
	if(delta_x>0)incx=1; //设置单步方向 
	else if (delta_x==0)incx=0;//垂直线 
	else {incx=-1;delta_x=-delta_x;}
	if(delta_y>0)incy=1;
	else if (delta_y==0)incy=0;//水平线 
	else {incy=-1;delta_y=-delta_x;}
	if(delta_x>delta_y)distance=delta_x; //选取基本增量坐标轴 
	else distance=delta_y;
	for(t=0;t<distance+1;t++)
	{
		OLED_DrawPoint(uRow,uCol,mode);//画点
		xerr+=delta_x;
		yerr+=delta_y;
		if(xerr>distance)
		{
			xerr-=distance;
			uRow+=incx;
		}
		if(yerr>distance)
		{
			yerr-=distance;
			uCol+=incy;
		}
	}
}
//x,y:圆心坐标
//r:圆的半径
void OLED_DrawCircle(uint8_t x,uint8_t y,uint8_t r)
{
	int a, b,num;
    a = 0;
    b = r;
    while(2 * b * b >= r * r)      
    {
        OLED_DrawPoint(x + a, y - b,1);
        OLED_DrawPoint(x - a, y - b,1);
        OLED_DrawPoint(x - a, y + b,1);
        OLED_DrawPoint(x + a, y + b,1);
 
        OLED_DrawPoint(x + b, y + a,1);
        OLED_DrawPoint(x + b, y - a,1);
        OLED_DrawPoint(x - b, y - a,1);
        OLED_DrawPoint(x - b, y + a,1);
        
        a++;
        num = (a * a + b * b) - r*r;//计算画的点离圆心的距离
        if(num > 0)
        {
            b--;
            a--;
        }
    }
}



//在指定位置显示一个字符,包括部分字符
//x:0~127
//y:0~63
//size1:选择字体 6x8/6x12/8x16/12x24
//mode:0,反色显示;1,正常显示
void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t chr,uint8_t size1,uint8_t mode)
{
	//检测不在ASCII范围的字符
#if 0
    if(chr<32||chr>126){
        OLED_Clear(); 
        OLED_ShowString(0,0,(unsigned char*)"None!",12,1);
        OLED_Refresh();
        HAL_Delay(1000);
        return;
	}
#else
    if(chr<32||chr>126){    
       chr=' ';        
    }
#endif    
	uint8_t i,m,temp,size2,chr1;
	uint8_t x0=x,y0=y;
	if(size1==8)size2=6;
	else size2=(size1/8+((size1%8)?1:0))*(size1/2);  //得到字体一个字符对应点阵集所占的字节数
	chr1=chr-' ';  //计算偏移后的值
	for(i=0;i<size2;i++)
	{
		if(size1==8)
		{temp=oled_asc2_0806[chr1][i];} //调用0806字体
		else if(size1==12)
        {temp=oled_asc2_1206[chr1][i];} //调用1206字体
		else if(size1==16)
        {temp=oled_asc2_1608[chr1][i];} //调用1608字体
		else if(size1==24)
        {temp=oled_asc2_2412[chr1][i];} //调用2412字体
		else return;
		for(m=0;m<8;m++)
		{
			if(temp&0x01)OLED_DrawPoint(x,y,mode);
			else OLED_DrawPoint(x,y,!mode);
			temp>>=1;
			y++;
		}
		x++;
		if((size1!=8)&&((x-x0)==size1/2))
		{x=x0;y0=y0+8;}
		y=y0;
  }
}



//显示字符串
//x,y:起点坐标  
//size1:字体大小 
//*chr:字符串起始地址 
//mode:0,反色显示;1,正常显示
//显示字符串
//x,y:起点坐标  
//size1:字体大小 
//*chr:字符串起始地址 
//mode:0,反色显示;1,正常显示
void OLED_ShowString(uint8_t x,uint8_t y,const uint8_t *p,uint8_t size,uint8_t mode) 
{
    uint8_t x_size=0;    
    if(size==8)
        x_size=6;
	else 
        x_size=size/2;
        
    while(*p!='\0')
    {       
        if(x>(128-x_size)){
            x=0;
            y+=size;
        }
        if(y>(64-size)){
            y=x=0;
            OLED_Clear();
        }
        OLED_ShowChar(x,y,*p,size,mode);	 
        x+=x_size;
        p++;
    }  
}

//m^n
uint32_t OLED_Pow(uint8_t m,uint8_t n)
{
	uint32_t result=1;
	while(n--)
	{
	  result*=m;
	}
	return result;
}

//显示数字
//x,y :起点坐标
//num :要显示的数字
//len :数字的位数
//size:字体大小
//mode:0,反色显示;1,正常显示
void OLED_ShowNum(uint8_t x,uint8_t y,uint32_t num,uint8_t len,uint8_t size1,uint8_t mode)
{
	uint8_t t,temp,m=0;
	if(size1==8)m=2;
	for(t=0;t<len;t++)
	{
		temp=(num/OLED_Pow(10,len-t-1))%10;
			if(temp==0)
			{
				OLED_ShowChar(x+(size1/2+m)*t,y,'0',size1,mode);
      }
			else 
			{
			  OLED_ShowChar(x+(size1/2+m)*t,y,temp+'0',size1,mode);
			}
  }
}
#if 0

// 新增函数：显示带小数点的字符
void OLED_ShowCharWithDot(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode)
{
    // 先显示普通字符
    OLED_ShowChar(x, y, chr, size1, mode);
    
    // 根据字体大小计算小数点位置
    uint8_t dotX = x;
    uint8_t dotY = y;
    
    if(size1 == 8) {
        dotX += 6; // 6x8字体的宽度是6
        dotY += 8; // 小数点放在字符底部
    } 
		else if(size1 == 12) {
        dotX += 6; // 6x12字体的宽度是6
        dotY += 12; // 小数点放在字符底部
    } 
		else if(size1 == 16) {
        dotX += 8; // 8x16字体的宽度是8
        dotY += 16; // 小数点放在字符底部
    } 
		else if(size1 == 24) {
        dotX += 12; // 12x24字体的宽度是12
        dotY += 24; // 小数点放在字符底部
    }
		dotX-=2;
		dotY-=2;
		
    // 绘制小数点
    OLED_DrawPoint(dotX, dotY, mode);
		
    if(size1 > 16) { // 对于大字体，可以画更大的点
        OLED_DrawPoint(dotX+1, dotY, mode);
        OLED_DrawPoint(dotX, dotY+1, mode);
        OLED_DrawPoint(dotX+1, dotY+1, mode);
    }
}

void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t integerLen, uint8_t decimalLen, uint8_t size1, uint8_t mode)
{
    uint8_t t, temp;
    uint8_t isOverflow = 0;
    
    // 参数校验
    if(integerLen < 1) integerLen = 1;
    if(decimalLen > 3) decimalLen = 3;
    
    // 处理符号
    uint8_t sign = '+';
    if(num < 0) {
        sign = '-';
        num = -num;
    }
    
    // 计算最大可显示整数值
    uint32_t maxInteger = 1;
    for(t = 0; t < integerLen; t++) maxInteger *= 10;
    maxInteger -= 1;
    
    // 更精确的四舍五入处理
    double roundedNum = (double)num;
    if(decimalLen > 0) {
        double factor = 1.0;
        for(t = 0; t < decimalLen; t++) factor *= 10.0;
        roundedNum = round(num * factor) / factor;
    } else {
        roundedNum = round(num);
    }
    
    // 获取整数部分
    uint32_t integerPart = (uint32_t)roundedNum;
    
    // 检查整数部分是否超界
    if(integerPart > maxInteger) {
        isOverflow = 1;
        integerPart = maxInteger;
        sign = '*';
    }
    
    // 更精确的小数处理
    uint16_t decimalPart = 0;
    if(decimalLen > 0) {
        double decimal = roundedNum - (double)integerPart;
        for(t = 0; t < decimalLen; t++) decimal *= 10.0;
        decimalPart = (uint16_t)round(decimal);
    }
    
    // 显示符号位
    OLED_ShowChar(x, y, sign, size1, 1);
    uint8_t x_offset = size1/2;
    
    // 显示整数部分（除最后一位）
    for(t = 0; t < integerLen - 1; t++) {
        temp = (integerPart / OLED_Pow(10, integerLen - 1 - t)) % 10;
        OLED_ShowChar(x + x_offset + (size1/2)*t, y, temp + '0', size1, 1);
    }
    
    // 显示最后一位整数和小数点（如果有小数）
    if(decimalLen > 0) {
        // 获取最后一位整数
        temp = integerPart % 10;
        // 显示带小数点的最后一位数字
        OLED_ShowCharWithDot(x + x_offset + (size1/2)*(integerLen - 1), y, temp + '0', size1, mode);
        
        // 显示小数部分
        for(t = 0; t < decimalLen; t++) {
            temp = (decimalPart / OLED_Pow(10, decimalLen - 1 - t)) % 10;
            OLED_ShowChar(x + x_offset + (size1/2)*(integerLen + t), y, temp + '0', size1, 1);
        }
    } else {
        // 没有小数时正常显示最后一位整数
        temp = integerPart % 10;
        OLED_ShowChar(x + x_offset + (size1/2)*(integerLen - 1), y, temp + '0', size1, 1);
    }
}

#else 

void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t integerLen, uint8_t decimalLen, uint8_t size1, uint8_t mode)
{
    uint8_t t, temp;
    
    // 参数校验
    if(integerLen < 1) integerLen = 1;
    if(decimalLen > 3) decimalLen = 3;
    
    // 处理符号
    uint8_t sign = '+';
    if(num < 0) {
        sign = '-';
        num = -num;
    }
    
    // 计算最大可显示整数值
    uint32_t maxInteger = 1;
    for(t = 0; t < integerLen; t++) maxInteger *= 10;
    maxInteger -= 1;
    
    // 更精确的四舍五入处理
    double roundedNum = (double)num;
    if(decimalLen > 0) {
        double factor = 1.0;
        for(t = 0; t < decimalLen; t++) factor *= 10.0;
        roundedNum = round(num * factor) / factor;
    } else {
        roundedNum = round(num);
    }
    
    // 获取整数部分
    uint32_t integerPart = (uint32_t)roundedNum;
    
    // 检查整数部分是否超界
    if(integerPart > maxInteger) {
        integerPart = maxInteger;
        sign = '*';
    }
    
    // 更精确的小数处理
    uint16_t decimalPart = 0;
    if(decimalLen > 0) {
        double decimal = roundedNum - (double)integerPart;
        for(t = 0; t < decimalLen; t++) decimal *= 10.0;
        decimalPart = (uint16_t)round(decimal);
    }
    
    // 显示符号位
    OLED_ShowChar(x, y, sign, size1, 1);
		
    uint8_t x_offset = size1/2;
    if(size1==8)
			x_offset+=2;
		
		
    // 显示整数部分
    for(t = 0; t < integerLen; t++) {
        temp = (integerPart / OLED_Pow(10, integerLen - 1 - t)) % 10;
        OLED_ShowChar(x + x_offset + (x_offset)*t, y, temp + '0', size1, 1);
    }
    
    // 显示小数部分
    if(decimalLen > 0) {
        OLED_ShowChar(x + x_offset + (x_offset)*integerLen, y, '.', size1, 1);
        
        for(t = 0; t < decimalLen; t++) {
            temp = (decimalPart / OLED_Pow(10, decimalLen - 1 - t)) % 10;
            OLED_ShowChar(x + x_offset + (x_offset)*(integerLen + 1 + t), y, temp + '0', size1, 1);
        }
    }
}

#endif
void oled_debug_interrupt(const uint8_t *p, float x)
{
    OLED_Clear();
    OLED_ShowString(0,0,(unsigned char*)"printf:",16,1);
    OLED_ShowFloat(0,16,x,8,1,16,0);
    OLED_Refresh();
    OLED_ShowString(0,48,(unsigned char*)">press",16,1);
    OLED_ShowString(0,32,(unsigned char*)p,16,1);
    
    OLED_Refresh();
    /*while(1) { 
        if(HAL_GPIO_ReadPin(KEY_USER_GPIO_Port,KEY_USER_Pin)==GPIO_PIN_RESET) {
            HAL_Delay(100);
            if(HAL_GPIO_ReadPin(KEY_USER_GPIO_Port,KEY_USER_Pin)==GPIO_PIN_RESET) {
                break;
            }
        }
    }*/
}

//x,y：起点坐标
//sizex,sizey,图片长宽
//BMP[]：要写入的图片数组
//mode:0,反色显示;1,正常显示
void OLED_ShowPicture(uint8_t x,uint8_t y,uint8_t sizex,uint8_t sizey,uint8_t BMP[],uint8_t mode)
{
	uint16_t j=0;
	uint8_t i,n,temp,m;
	uint8_t x0=x,y0=y;
	sizey=sizey/8+((sizey%8)?1:0);
	for(n=0;n<sizey;n++)
	{
		 for(i=0;i<sizex;i++)
		 {
				temp=BMP[j];
				j++;
				for(m=0;m<8;m++)
				{
					if(temp&0x01)OLED_DrawPoint(x,y,mode);
					else OLED_DrawPoint(x,y,!mode);
					temp>>=1;
					y++;
				}
				x++;
				if((x-x0)==sizex)
				{
					x=x0;
					y0=y0+8;
				}
				y=y0;
     }
	 }
}

void OLED_Test(void){
    for(int i=0;i<128;i++){
        for(int j=0;j<64;j++){
            OLED_DrawPoint(i,j,1);
            //OLED_Refresh();                          
        }
        OLED_Refresh();    
    }
    HAL_Delay(500);
    OLED_Clear();
    HAL_Delay(500);
}

void fps(void){
    int time=HAL_GetTick(),count=0;
    while (1){
        OLED_ShowString(0,0,(unsigned char*)"fps",12,1);
        OLED_ShowString(0,24,(unsigned char*)"asasasdadadad!@12*&%^&*%@%^&*((saydgahgsd35a464aasadsaddasaddk",12,1);
        if(HAL_GetTick()-time>=1000){
            OLED_ShowNum(128-6*3,0,count,3,12,1);
            //LCD_ShowNum(LCD_W-3*xsize,1*ysize,count,3,ysize,0,RED,WHITE);
            OLED_Refresh();
            count=0;
            time=HAL_GetTick();
        }
        OLED_Refresh();
        //OLED_Clear();
        count++; 
    }
}
/**
  * @brief  在OLED上显示二进制数
  * @param  x,y: 起始坐标
  * @param  num: 要显示的数字
  * @param  len: 显示位数（自动补零）
  * @param  size1: 字体大小
  * @param  mode: 0-反色显示 1-正常显示
  * @retval 无
  */
void OLED_ShowBin(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
    uint8_t temp;
    uint8_t x_offset = size1/2;
    if(size1 == 8) x_offset += 2;
    
    // 从高位到低位逐位显示
    for(uint8_t t=0; t<len; t++) {
        temp = (num >> (len-1-t)) & 0x01; // 获取第t位
        OLED_ShowChar(x + x_offset*t, y, temp + '0', size1, mode);
    }
}

/**
  * @brief  在OLED上显示十六进制数
  * @param  x,y: 起始坐标
  * @param  num: 要显示的数字
  * @param  len: 显示位数（自动补零）
  * @param  size1: 字体大小
  * @param  mode: 0-反色显示 1-正常显示
  * @retval 无
  */
void OLED_ShowHex(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
    uint8_t temp;
    uint8_t x_offset = size1/2;
    if(size1 == 8) x_offset += 2;
    
    // 从高位到低位逐位显示
    for(uint8_t t=0; t<len; t++) {
        temp = (num >> ((len-1-t)*4)) & 0x0F; // 获取第t个十六进制位
        
        // 转换为ASCII字符
        if(temp < 10) temp += '0';
        else temp += ('A'-10);
        
        OLED_ShowChar(x + x_offset*t, y, temp, size1, mode);
    }
}

// 带前缀的十六进制显示（如"0x1234"）
void OLED_ShowHexWithPrefix(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
    // 显示"0x"前缀
    uint8_t x_size=size1/2;
    if(size1==8)
        x_size=6;
    
    OLED_ShowChar(x, y, '0', size1, mode);
    OLED_ShowChar(x + x_size, y, 'x', size1, mode);
    
    // 显示数值部分
    OLED_ShowHex(x + x_size*2, y, num, len, size1, mode);
}

// 带前缀的二进制显示（如"b1010"）
void OLED_ShowBinWithPrefix(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
    // 显示"b"前缀
    OLED_ShowChar(x, y, 'b', size1, mode);
    
    uint8_t x_size=size1/2;
    if(size1==8)
        x_size=6;
    
    // 显示数值部分
    OLED_ShowBin(x + x_size, y, num, len, size1, mode);
}

