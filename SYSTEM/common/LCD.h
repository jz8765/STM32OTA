#ifndef LCD_H_
#define LCD_H_
#include <stdint.h>

#define LCD_W 128
#define LCD_H 64
void LCD_WR_DATA8(char da); //发送数据-8位参数
void LCD_WR_DATA(int da);
void LCD_WR_REG(char da);
void ControlLCDLight(unsigned char opVal);
void LCD_FullFill( unsigned char FillData );
void LCD_GPIO_Config(void);
void LCD_init(void);

void display(unsigned char dat1,unsigned char dat2);
void displaychar(unsigned char const *p);

void LCD_ShowChar(unsigned char col,unsigned char page,unsigned char Order);
void LCD_ShowStr(unsigned char col,unsigned char page,unsigned char *puts);
void LCD_ShowNum(unsigned char col,unsigned char page,unsigned char Num);
void LCD_ShowBmp( unsigned char const *puts );
void ShowString(int16_t X, int16_t Y, char *String, uint8_t FontSize);

void displayhz(void);
void RefreshQOS(int qos);
void RefreshTemp(float temp);
void RefreshHumi(float humi);
void RefreshPressure(float pressure);
void RefreshDepth(float depth);
void RefreshDipperState(int iState);
void ShowDeviceInfo();
#endif
