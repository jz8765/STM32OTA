#include "OTA.h"
#include "delay.h"
#include "sys.h"
#include "string.h"
#include "stdio.h"
#include "stdarg.h"
#include "uart.h"
#include "24c08.h"
#include "adc.h"
#include "gpio.h"
#include "4G.h"
#include "wdt.h"
#include "oled.h"
#include "protocol.h"
#include "led.h"
#include "myrtc.h"
#include "sht30.h"
#include "med_ADS1220.h"
#include "FreeRTOS.h"
#include "task.h"
#include "LCD.h"

// 多线程相关说明
// 任务优先级
#define START_TASK_PRIO 1
// 任务堆栈大小
#define START_STK_SIZE 128
// 任务句柄
TaskHandle_t StartTask_Handler;
// 任务函数
void start_task(void *pvParameters);
// 任务优先级
#define MQTT_TASK_PRIO 2
// 任务堆栈大小
#define MQTT_STK_SIZE 1024  //原来512
// 任务句柄
TaskHandle_t MQTTTask_Handler;
// 任务函数
void mqtt_task(void *pvParameters);
// 任务优先级
#define OTA_TASK_PRIO 3
// 任务堆栈大小
#define OTA_STK_SIZE 50
// 任务句柄
TaskHandle_t OTATask_Handler;
// 任务函数
void OTA_task(void *pvParameters);
// 任务优先级
#define SENSOR_TASK_PRIO 4
// 任务堆栈大小
#define SENSOR_STK_SIZE 10
// 任务句柄 
TaskHandle_t SENSORTask_Handler;
// 任务函数
void sensor_task(void *pvParameters);
extern uint16_t Uart3RxLen;
extern uint8_t Uart3Rxbuf[UART3_BUFF_LEN];
extern uint8_t Uart3Txbuf[UART3_BUFF_LEN];
extern EC20_4G CC_EC20_4G;
extern unsigned long g_Uptime;
extern int g_flag;
unsigned char mqttRecv[5] = {0};
char cMyTopic[64];
float  g_fTemp =0;
MQTTCfg gMqttCfg                     = {0};
DevInfo gDevInfo                     = {0};
LiquidAlarmInfo gLiquidAlarmInfoBuff = {0};
int Task_Processing(void);
uint32_t uid[3];
// 主函数，采用外部8M晶振，72M系统主频，可以在void SetSysClock(void)函数中选择主频率设置
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); // 设置系统中断优先级分组4
    delay_init();                                   // 延时函数初始化,通过Systick中断实现1ms延时功能
    usart3_init();
    uart1_init(9600);
    uart2_init(9600);
    printf("\n\n\n\n\n\n\n\n\n\n\n\n                  OTA1.200 start on RTOS at %x.\r\n",SCB->VTOR);
    float fDepthValue = 0;
    float fTemp18B20  = 0;
    // EEPROM初始化
    IIC_GPIO_Config_Init();
    IIC_Init();
    // ADC初始化
    ADC_GPIO_Config_Init(); //注释这里会卡死？
    ADC_Config_Init();//后面有相关操作需要初始化才行

    // GPIO初始化
    GPIO_Config_InitPB4();
    GPIO_Config_InitPB();

    GPIO_Config_InitPAInput();
    GPIO_Config_InitPAOutput();
    GPIO_Config_InitPCOutput();
    WDT_Init();  // 启动看门狗
   	FeedDog();
//goto next;
    u8 ResetCount = ResetCnt();//读取连续复位次数同时复位次数加一
    boot_main(); //检查升级标志，决定是否进入用户程序
//next:
    Init18B20_GPIO();
    MyRTC_Init();
    read_uid(uid);//cpu sn
    printf("Device CPUID: %08lX-%08lX-%08lX\n", uid[2], uid[1], uid[0]);
    ReadDevInfo(&gDevInfo);//芯片损坏，无法返回
    ReadServerCfg(&gMqttCfg);
    printf("gDevInfo.iIsMaster=%d.\r\n",gDevInfo.iIsMaster);
    ReadLiquidAlarmInfo(&gLiquidAlarmInfoBuff);

    if (gLiquidAlarmInfoBuff.iRange == 1)
	{
		ControlLCDLight(1); 
        
		LCD_init();
		ShowDeviceInfo();
	}
    else
    {
        OLED_Init();//OLED初始化不能进行两次，否则会死机，所以放在后面
        OLED_ShowString(20, 24, "易.点.消.防", OLED_8X16);
        OLED_Update();
    }
    
    gFlagMaster = gDevInfo.iIsMaster;
    memcpy(cMyTopic, gMqttCfg.ServerTopic, strlen(gMqttCfg.ServerTopic));
    OLED_Clear();
    for(int i = 0; i < 4; i++)
    {
            fTemp18B20 = DS18B20_Get_Temp();
    }
    /*OLED_ShowString(0, 0, "深度", OLED_8X16);
    OLED_ShowString(34, 0, ":", OLED_8X16);
    OLED_ShowFloatNum(42, 0, fDepthValue/100, 1, 2,OLED_8X16);
    OLED_ShowString(110, 0, "m", OLED_8X16);*/

    /*OLED_ShowString(0, 18, "温度：", OLED_8X16);
    OLED_ShowString(34, 18, ":", OLED_8X16);
    OLED_ShowFloatNum(42, 18, fTemp18B20, 3, 3,OLED_8X16);
    OLED_ShowString(110, 18, "℃", OLED_8X16);

    OLED_ShowString(0, 36, "状态", OLED_8X16);
    OLED_ShowString(34, 36, ":", OLED_8X16);
    OLED_ShowString(44, 36, "未连接", OLED_8X16);
    OLED_Update();*/

    FeedDog();
    // 创建开始任务
    xTaskCreate((TaskFunction_t)start_task,          // 任务函数
                (const char *)"start_task",          // 任务名称
                (uint16_t)START_STK_SIZE,            // 任务堆栈大小
                (void *)NULL,                        // 传递给任务函数的参数
                (UBaseType_t)START_TASK_PRIO,        // 任务优先级
                (TaskHandle_t *)&StartTask_Handler); // 任务句柄
    vTaskStartScheduler();
    
    while (1) ;
}

// 开始任务任务函数
void start_task(void *pvParameters)
{
    taskENTER_CRITICAL(); // 进入临界区
    // 创建LED0任务
    xTaskCreate((TaskFunction_t)mqtt_task,
                (const char *)"mqtt_task",
                (uint16_t)MQTT_STK_SIZE,
                (void *)NULL,
                (UBaseType_t)MQTT_TASK_PRIO,
                (TaskHandle_t *)&MQTTTask_Handler);
    // 创建OTA任务
    xTaskCreate((TaskFunction_t)OTA_task,
                (const char *)"OTA_task",
                (uint16_t)OTA_STK_SIZE,
                (void *)NULL,
                (UBaseType_t)OTA_TASK_PRIO,
                (TaskHandle_t *)&OTATask_Handler);
    // 创建LED1任务
    xTaskCreate((TaskFunction_t)sensor_task,
                (const char *)"sensor_task",
                (uint16_t)SENSOR_STK_SIZE,
                (void *)NULL,
                (UBaseType_t)SENSOR_TASK_PRIO,
                (TaskHandle_t *)&SENSORTask_Handler);
    vTaskDelete(StartTask_Handler); // 删除开始任务
    taskEXIT_CRITICAL();            // 退出临界区
}

void mqtt_task(void *pvParameters)
{//低优先级2
    while (1) {
uint16_t high_water = uxTaskGetStackHighWaterMark(NULL);
if (high_water < 100) {  // 堆栈剩余不足100字节
            printf("Warning : Stack low =%d\n", high_water);
        }
        Task_Processing();
//        extern void usart3_recvOTA(int, const char*);
//        usart3_recvOTA(30, "+QMTRECV:"); // jz4
        vTaskDelay(50);
    }
}

void OTA_task(void *pvParameters)
{//中优先级3
    while (1) {
    if (g_Uptime > 20) {
            //extern void usart3_recvOTA(int, const char*);
            //usart3_recvOTA(30, "+QMTRECV:"); // jz4 reset 同时在两个任务中访问串口3，必须设置互斥量
         }
    else {
        vTaskDelay(50);
        //printf("Warning : uptime =%d\n", g_Uptime);
    }
        vTaskDelay(20);
        //FeedDog();
    }
}
void sensor_task(void *pvParameters)
{//高优先级4
    while (1) {
        vTaskDelay(1);
        UART3_RecvDealwith(); // 1ms调用查询一次是否有新数据
    }
}
// systick中断服务函数,使用ucos时用到
void SysTick_Handler(void)
{

    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) // 系统已经运行
    {
        extern void xPortSysTickHandler(void);
        xPortSysTickHandler();
    }
}

int Task_Processing(void)
{
    char cClientID[64];
    int iRet = 0;
    static int errCnt = 0;
    if (0 == CC_EC20_4G.MQTT_ConnectState) {
    int times       = 10;
    sprintf(cClientID, "%s", gDevInfo.cDeviceId);
    do {
        printf("Init_4G:%d\r\n", iRet);
        iRet = Init_4G();
        times--;
        if(0==CreatMqtt(cClientID)) iRet=-1;// 创建MQTT连接失败继续重连
        if (times == 0) {//10次以后重启
        while(1)  printf("Connect 10 times out ! iRet=%d\r\n",iRet);
        }
    } while (iRet < 9);
    CC_EC20_4G.MQTT_ConnectState = 1;
    printf("clientID:%s\r\n", cClientID);
    // 订阅主题也要和后台一致
    // 自编后台测试程序可以完成收发数据，分包传送二进制文件
    OLED_ClearArea(44, 36, 84, 16);
    if(CC_EC20_4G.MQTT_ConnectState==1) OLED_ShowString(44, 36, "已连接", OLED_8X16);
    else OLED_ShowString(44, 36, "未连接", OLED_8X16);
    }
    usart3_recvOTA(30, "+QMTRECV:",gDevInfo.cDeviceId); // jz4
    float f = 0;
    f = 6000 - g_Uptime + (float)Uart3RxLen/1000.0f;
    //OLED_ShowFloatNum(42, 0, f, 4, 3,OLED_8X16);
    //OLED_Update();
    if (g_Uptime++ % 150 == 0) 
    {//实测15秒左右
        char tbuf[32];
        sprintf(tbuf, "{wait g_Uptime=%d }", g_Uptime);
        //if(PublishMQTTMsg("demo/testMq4Iot", tbuf,strlen(tbuf))<0)
        if(publish(tbuf)<0)
        {
            printf("errCnt:%d %s len=%d\r\n",errCnt,tbuf,strlen(tbuf));
            if (errCnt++ >= 2)
            {
                printf("Error:Mqtt disconnect reboot the system....\r\n");
                //硬复位4G模块
                while(1);
            }
        }
        if (g_Uptime >=6000) {
            // todo:10分钟升级超时复位
            AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, 0x05); //标记升级状态标志为升级超时错误，重启后进入应用程序，不再恢复备份程序（原来是e3，因为改变了备份流程，所以恢复会导致应用被错误覆盖）
            while(1)  printf("Update 10 mins time out %d....\r\n",g_Uptime);
        }
    }
    FeedDog();
    return 0;
}
