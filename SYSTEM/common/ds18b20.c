//1us等待
#include "delay.h"
#include "sys.h"
#include <stdio.h>
#include "ds18b20.h"


void Delay_us(uint32_t nus)
{
  uint32_t tickStart, tickCur, tickCnt;
  uint32_t tickMax = SysTick->LOAD;
  uint32_t udelay_value = (SysTick->LOAD/1000)*nus;

  tickStart = SysTick->VAL;
  while(1)
  {
    tickCur = SysTick->VAL;
    tickCnt = (tickStart < tickCur) ? (tickMax+tickStart-tickCur) : (tickStart-tickCur);
    if (tickCnt > udelay_value)
      break;
  }
}

const unsigned char  CrcTable [256]={
0,  94, 188,  226,  97,  63,  221,  131,  194,  156,  126,  32,  163,  253,  31,  65,
157,  195,  33,  127,  252,  162,  64,  30,  95,  1,  227,  189,  62,  96,  130,  220,
35,  125,  159,  193,  66,  28,  254,  160,  225,  191,  93,  3,  128,  222,  60,  98,
190,  224,  2,  92,  223,  129,  99,  61,  124,  34,  192,  158,  29,  67,  161,  255,
70,  24,  250,  164,  39,  121,  155,  197,  132,  218,  56,  102,  229,  187,  89,  7,
219,  133, 103,  57,  186,  228,  6,  88,  25,  71,  165,  251,  120,  38,  196,  154,
101,  59, 217,  135,  4,  90,  184,  230,  167,  249,  27,  69,  198,  152,  122,  36,
248,  166, 68,  26,  153,  199,  37,  123,  58,  100,  134,  216,  91,  5,  231,  185,
140,  210, 48,  110,  237,  179,  81,  15,  78,  16,  242,  172,  47,  113,  147,  205,
17,  79,  173,  243,  112,  46,  204,  146,  211,  141,  111,  49,  178,  236,  14,  80,
175,  241, 19,  77,  206,  144,  114,  44,  109,  51,  209,  143,  12,  82,  176,  238,
50,  108,  142,  208,  83,  13,  239,  177,  240,  174,  76,  18,  145,  207,  45,  115,
202,  148, 118,  40,  171,  245,  23,  73,  8,  86,  180,  234,  105,  55,  213, 139,
87,  9,  235,  181,  54,  104,  138,  212,  149,  203,  41,  119,  244,  170,  72,  22,
233,  183,  85,  11,  136,  214,  52,  106,  43,  117,  151,  201,  74,  20,  246,  168,
116,  42,  200,  150,  21,  75,  169,  247,  182,  232,  10,  84,  215,  137,  107,  53}; 

/************************************************************
*Function:18B20初始化
*parameter:
*Return:
*Modify:
*************************************************************/
int Init18B20_GPIO(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(DS18B20_CLK, ENABLE);	 //使能PB端口时钟使能
	GPIO_InitStructure.GPIO_Pin = DS18B20_PIN;	//PA0端口配置
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; //推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//IO口速度为50MHz
	GPIO_Init(DS18B20_GPIO, &GPIO_InitStructure);					 //根据设定参数初始化GPIOA
}

int Init18b20 (void)
{
			int flag1 = -1;
			GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_SET);
			Delay_us(2); //延时2微秒

			GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_RESET);

			Delay_us(490);   //delay 530 uS//80
			 GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_SET);
			Delay_us(100);   //delay 100 uS//14
			if(GPIO_ReadInputDataBit(DS18B20_GPIO ,DS18B20_PIN)== 0)
				flag1 = 1;   //detect 1820 success!
			else
				flag1 = 0;    //detect 1820 fail!
			Delay_us(140);        //延时480微秒
			GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_SET);
			
			return flag1;

}


/************************************************************
*Function:向18B20写入一个字节
*parameter:
*Return:
*Modify:
*************************************************************/
void WriteByte (unsigned char  wr)  //单字节写入
{
	unsigned char  i;
	for (i=0;i<8;i++)
	{
	 GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_RESET);
    	Delay_us(2);
		if(wr&0x01)	 GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_SET);
		else   GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_RESET);
		Delay_us(45);   //delay 45 uS //5
		
		GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_SET);
		wr >>= 1;
	}
}

/************************************************************
*Function:读18B20的一个字节
*parameter:
*Return:
*Modify:
*************************************************************/
unsigned char ReadByte (void)     //读取单字节
{
	unsigned char  i,u=0;
	for(i=0;i<8;i++)
	{		
		GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_RESET);
		Delay_us (2);
		u >>= 1;
	
		GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_SET);
		Delay_us (4);
		if(GPIO_ReadInputDataBit(DS18B20_GPIO , DS18B20_PIN) == 1)
		u |= 0x80;
		Delay_us (45);//65
	}
	return(u);
}


/************************************************************
*Function:读18B20寄存器内容,DS18B20共8个寄存器，每个寄存器1字节。
					Byte0   温度LSB
					Byte1   温度MSB
					Byte2   温度报警阈值TH 寄存器
					Byte3   温度报警阈值TH 寄存器
					Byte4   配置寄存器
					Byte5   保留 默认值FFH
					Byte6   保留
					Byte7   保留 默认值10H
					Byte8   CRC
*parameter: num 读取寄存器数量从0开始，每个寄存器一个字节
						value：读取的数据值。
*Return:
*Modify:
*************************************************************/
unsigned char Read_18B20(unsigned char num,unsigned char *value)
{
	 unsigned char  *p;
	 p = value;
	 unsigned char  i;
	 for(i=0;i<num;i++)
	 {
		  *p = ReadByte();
		  p++;
	 }
	 return 0;
}

/************************************************************
*Function:CRC校验
*parameter:
*Return:
*Modify:
*************************************************************/
unsigned char Temp_CRC (unsigned char num,unsigned char *DS18B20_Memory_Value)
{
   	unsigned char  i,crc_data=0;
		if(DS18B20_Memory_Value == NULL)
		{
				return -1;
		}
  	for(i=0;i<num;i++)  //查表校验
    	crc_data = CrcTable[crc_data^DS18B20_Memory_Value[i]];
    return (crc_data);
}




/************************************************************
*Function:内部配置
*parameter: Temp_Upper_Limit 温度上限
						Temp_Lower_Limit 温度下限
Temp_Resolution  温度的分辨率 1F:9位分辨率；3F：10位分辨率；5F：11位分辨率；7F：12位分辨率
*Return:
*Modify:
*************************************************************/
void Config18b20 (int Temp_Upper_Limit,int Temp_Lower_Limit,int Temp_Resolution)  //重新配置报警限定值和分辨率
{
		
     Init18b20();
     WriteByte(0xcc);  //skip rom
     WriteByte(0x4e);  //write scratchpad
     WriteByte(Temp_Upper_Limit);  //上限
     WriteByte(Temp_Lower_Limit);  //下限
     WriteByte(Temp_Resolution);     //set 12 bit (0.125)

     Init18b20();
     WriteByte(0xcc);  //skip rom
     WriteByte(0x48);  //保存设定值
		 GPIO_WriteBit(DS18B20_GPIO, DS18B20_PIN,Bit_SET);
		 delay_ms (15);

     Init18b20();
     WriteByte(0xcc);  //skip rom
     WriteByte(0xb8);  //回调设定值
		 while(GPIO_ReadInputDataBit(DS18B20_GPIO ,DS18B20_PIN)== 0);
		 delay_ms (10);
}

/************************************************************
*Function:读18B20ID
*parameter:
*Return:
*Modify:
*************************************************************/
int8_t ReadID (unsigned char *ID_Value)//读取器件 id
{
	
	if(ID_Value == NULL)
	{
			return -1;
	}
	
	Init18b20();
	WriteByte(0x33);  //read rom
  Read_18B20(8,ID_Value);
//	for(int i =0; i < 8;i++)
//	{

//			printf("ID[%d] = %x  \r\n",i,ID_Value[i]);
//	
//	}
	 return 0;
	
}


//获取温度
float DS18B20_Get_Temp(void)
{
		uint8_t tpmsb,tplsb;
		short s_tem;
	  float f_tem;
		unsigned char buff[10];
//	  ReadID(buff);

		if(Init18b20() != 1)
		{
				return -1;
		
		}
		WriteByte(0xcc);   //skip rom
	  WriteByte(0x44);   //Temperature convert
		delay_ms(20);
		
		
		if(Init18b20() != 1)
		{
			 return -1;
		
		}
	  WriteByte(0xcc);   //skip rom
	  WriteByte(0xbe);   //read Temperature
		Read_18B20(9,buff);
		
		if(Temp_CRC(9,buff) != 0)
		{
			return -1;
		}
		printf("CRC = %x \r\n",Temp_CRC(9,buff));
//		for(int i = 0; i < 9; i++)
//		{
//		
//				printf("map[%i] = %x \r\n",i,buff[i]);
//		}
		tplsb = buff[0];
		tpmsb = buff[1];

		s_tem = tpmsb << 8;
		s_tem = s_tem | (tplsb);

		
		if(s_tem < 0)
			f_tem = (~s_tem+1) *0.625;
		else
			f_tem = (s_tem*0.625);

		
		
		
		return f_tem / 10.0;
	
		
}


