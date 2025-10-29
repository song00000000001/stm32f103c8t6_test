适用于0.96寸oled_SSD1315驱动ic_协议I2C(32帧)/SPI(81帧）

1.cubemx配置好i2c或者spi。	
  注意:spi屏幕需要额外配置OLED_DC，和OLED_RES作为gpio_output引脚，且OLED_DC的gpio_output_level为high，
  注意:i2c可以配置为fast mode，速度更快。此外，stm32f103c8t6在配置i2c1时，默认使用B6,B7引脚，当它们被占用时，会自动切换到B8B9引脚。

2.复制文件夹到工程里面，然后在组管理器中导入文件，然后在tagets/c++导入文件夹

3.根据配置的i2c和spi修改.h文件中的oled_spi/oled_i2c（hspi1，hi2c1）,并根据协议修改OLED_INTERFACE

4.main.c先include"oled.h",然后在main函数调用oled_init()

5.调用对应显示函数oled_showxxx
注意：每次使用oled_show之后，都要调用oled_refresh()才会刷新显示