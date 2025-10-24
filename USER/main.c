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
#include "transport.h"
#include "MQTTPacket.h"
#include "lora.h"
#include "wdt.h"
#include "ds18b20.h"
#include "oled.h"
#include "cJSON.h"
#include "protocol.h"
#include "relay.h"
#include "led.h"
#include "myrtc.h"
#include "switching.h"
#include "key.h"
#include "sht30.h"
#include "med_ADS1220.h"
#include "OTA.h"

#include "FreeRTOS.h"
#include "task.h"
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
extern uint16_t g_uart1_recv_len;
extern uint16_t g_uart2_recv_len;
extern uint8_t g_uart2_buff[128];
extern char gGetinfoFlag;

extern unsigned long g_Uptime;
extern int EC20_Conn1(char *ip, int port);
extern int MQTT_Ping(void);
extern int MQTTSerialize_publish(unsigned char *buf, int buflen, unsigned char dup, int qos, unsigned char retained, unsigned short packetid,
                                 MQTTString topicName, unsigned char *payload, int payloadlen);
extern int g_flag;
uint16_t flag10ms       = 0;
uint16_t flag10mscount  = 0;
uint16_t flag100ms      = 0;
uint16_t flag100mscount = 0;
uint16_t flag1s         = 0;
uint16_t flag1scount    = 0;
uint16_t flag110s       = 0;
// 主函数，采用外部8M晶振，72M系统主频，可以在void SetSysClock(void)函数中选择主频率设置

unsigned char mqttRecv[5] = {0};
char cMyTopic[64];
MQTTCfg gMqttCfg                  ;//   = {0};
DevInfo gDevInfo                     = {0};
LiquidAlarmInfo gLiquidAlarmInfoBuff = {0};
int Task_Processing(void);
int Slave_Task_Processing(void);
uint32_t uid[3];

// 主函数，采用外部8M晶振，72M系统主频，可以在void SetSysClock(void)函数中选择主频率设置
int main(void)
{
	//	SCB->VTOR=FLASH_BASE | FLASH_APP2_ADDR; //jz1
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); // 设置系统中断优先级分组4
    delay_init();                                   // 延时函数初始化,通过Systick中断实现1ms延时功能
    usart3_init();
    uart1_init(9600);
    uart2_init(9600);
    printf("\n\n\n\n\n\n\n\n\n\n\n\n                  OTA1.165 start on RTOS at %x.\r\n",SCB->VTOR);
     float fDepthValue = 0;
     float fTemp18B20  = 0;
    // EEPROM初始化
    IIC_GPIO_Config_Init();
    IIC_Init();
	//Test24C64RW();
//copy_backup_to_run();
//	Erase_page(BACKUP_FLAG_ADDR,50);
//	copy_run_to_backup();
    //OTA_Erase();
    //AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, 0x00);//退出反复回滚
    //iap_load_app(FLASH_APP2_ADDR);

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

/*      uint8_t md5_val[16];
	calc_app2_md5(FLASH_APP2_ADDR, 73520, md5_val);
	print_md5(md5_val);
 */ 
//delay_ms(50);
//printf("CPU ID: %X\n", SCB->CPUID);

   	FeedDog();
    u8 ResetCount = ResetCnt();//读取连续复位次数
    boot_main(); //检查升级标志，决定是否进入用户程序
    /* u8 flag=AT24C08_ReadOneByte(FLASH_FLAG_ADDR);//读取升级标志
    if((ResetCount+1) % 9 != 0)
    {
        printf("ResetCount=%d!\n",ResetCount);
        if(flag== 1 && SCB->VTOR==START_ADDRESS)
        {
            if(((*(vu32*)(FLASH_APP2_ADDR+4))&0xFF000000)==0x08000000)
            {//判断地址是否合法
                printf("Enter App2!\n");
                iap_load_app(FLASH_APP2_ADDR);
            }
            else  printf("FLASH2 address is error!\n");
        }
    }
    else printf("Reset count % 9 %d\n",ResetCnt); */
    OLED_Init();//OLED初始化不能进行两次，否则会死机，所以放在后面
    OLED_ShowString(20, 24, "易 点 消 防", OLED_8X16);
    OLED_Update();
    Init18B20_GPIO();
    MyRTC_Init();


		read_uid(uid);//cpu sn
		printf("Device CPUID: %08lX-%08lX-%08lX\n", uid[2], uid[1], uid[0]);
    //gMqttCfg.iPort += 1883;
	//	strcpy(gMqttCfg.ServerAddr,"ydxf.com.cn");
    //strcpy(gMqttCfg.UserName,"GID_Equip@@@e_100_000121");
    //WriteServerCfg(&gMqttCfg);//放开可验证读写功能
    //WriteLiquidAlarmInfo(&pInfo);
    //Test24C64();
    //Test24C64RW();
    /* ReadDevInfo(&gDevInfo);//芯片损坏，无法返回
    //if (gDevInfo.iReportInterval < 0)//烧完程序之后第一次写一下，防止产线写序列号时异常
    {
        //memset(&gDevInfo,0,sizeof(gDevInfo));
        gDevInfo.iIsMaster += 10;
			strcpy(gDevInfo.cDeviceId,"e_000_000052");
			gDevInfo.iReportInterval+=5;
        //WriteDevInfo(&gDevInfo);
    } */
    ReadDevInfo(&gDevInfo);//芯片损坏，无法返回
    ReadServerCfg(&gMqttCfg);
    printf("gDevInfo.iIsMaster=%d.\r\n",gDevInfo.iIsMaster);
    ReadLiquidAlarmInfo(&gLiquidAlarmInfoBuff);
    
    gFlagMaster = gDevInfo.iIsMaster;
    memcpy(cMyTopic, gMqttCfg.ServerTopic, strlen(gMqttCfg.ServerTopic));
        OLED_Clear();
            for(int i = 0; i < 4; i++)
            {
                    //fDepthValue = GetLiquidDepth();
                    fTemp18B20 = DS18B20_Get_Temp();

            }
            OLED_ShowString(0, 0, "深度", OLED_8X16);
            OLED_ShowString(34, 0, ":", OLED_8X16);
            OLED_ShowFloatNum(42, 0, fDepthValue/100, 1, 2,OLED_8X16);
            OLED_ShowString(110, 0, "m", OLED_8X16);

            OLED_ShowString(0, 18, "温度：", OLED_8X16);
            OLED_ShowString(34, 18, ":", OLED_8X16);
            OLED_ShowFloatNum(42, 18, fTemp18B20, 3, 3,OLED_8X16);
            OLED_ShowString(110, 18, "℃", OLED_8X16);

            OLED_ShowString(0, 36, "状态", OLED_8X16);
            OLED_ShowString(34, 36, ":", OLED_8X16);
            OLED_ShowString(44, 36, "未连接", OLED_8X16);

    //		OLED_ShowString(0, 54, "ID", OLED_6X8);
    //		OLED_ShowString(34, 54, ":", OLED_6X8);
    //		OLED_ShowString(44, 54, "e_100_000059", OLED_6X8);

                    

            OLED_Update();

//vTaskDelay(1000); //必须在多任务启动以后才能使用
//uint32_t start_time = HAL_GetTick();  //缺少库文件支持      
//printf("Begin Update!%d\n",start_time);

FeedDog();
    // 创建开始任务
    xTaskCreate((TaskFunction_t)start_task,          // 任务函数
                (const char *)"start_task",          // 任务名称
                (uint16_t)START_STK_SIZE,            // 任务堆栈大小
                (void *)NULL,                        // 传递给任务函数的参数
                (UBaseType_t)START_TASK_PRIO,        // 任务优先级
                (TaskHandle_t *)&StartTask_Handler); // 任务句柄
    vTaskStartScheduler();

    
    while (1) {
    }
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

    int i, j = 0;
    char cClientID[64];
    //char cTopic[64] = {0};
    int iRet        = 0;
    int times       = 10;

    //int payloadlen_in         = 0;
    //unsigned char *payload_in = NULL;
    //unsigned char dup         = 0;
    //int qos                   = 0;
    //unsigned char retained    = 0;
    //unsigned short msgid      = 0;
    //MQTTString receivedTopic  = MQTTString_initializer;

    unsigned long lastPing = 0, lastReport = 0;
    static int errCnt             = 0;
    // static unsigned char subState = 0;
    // printf("errcnt=%d\r\n",errCnt);
    myrtc_struct myrtc_time;
    int sendInterval = 120;
    char cJsonMessagebuff[128] = {0};

    char msgBuf[256];
    MqttMessageStruct Messagebuf;
    int ilen = 0;

    sendInterval = gDevInfo.iReportInterval;
    sprintf(cClientID, "%s@@@%s", gMqttCfg.MqttGroup, gDevInfo.cDeviceId);
    if (0 == CC_EC20_4G.MQTT_ConnectState) {
        extern int mqttjz(char*);
        do {
            printf("Init_4G:%d\r\n", iRet);
            iRet = Init_4G();
            times--;
            if (times == 0) {
                goto leave;
            }
        } while (iRet < 9);
        CC_EC20_4G.MQTT_ConnectState = CreatMqtt(cClientID); // jz2
        printf("clientID:%s\r\n", cClientID);
        // 订阅主题也要和后台一致
        // 自编后台测试程序可以完成收发数据，分包传送二进制文件
        OLED_ClearArea(44, 36, 84, 16);
        OLED_ShowString(44, 36, "已连接", OLED_8X16);

        OLED_Update();

        
    }
        usart3_recvOTA(30, "+QMTRECV:",gDevInfo.cDeviceId); // jz4
	//	CheckUpdate();
    //iRet = CheckUpdate((unsigned char*)cJsonMessagebuff,sizeof(cJsonMessagebuff));
        //vTaskDelay(50);

 //   if (g_Uptime % 11 == 0 && g_Uptime != lastPing && g_flag == 1) 
    //{
        //lastPing = g_Uptime;
        //g_flag   = 0;
        //printf("g_Uptime = %ld  lastPing= %ld !!!11s!!!!!!!!!!!!!!!!\r\n", g_Uptime, lastPing);

        //OLED_ShowFloatNum(42, 0, GetLiquidDepth() / 100, 1, 2, OLED_8X16);
        //OLED_ShowFloatNum(42, 18, DS18B20_Get_Temp(), 3, 3, OLED_8X16);
        //OLED_Update();
    //}
//    if ((g_Uptime % 5 == 0) && (g_Uptime != lastPing) && g_flag == 1) // 65
    if (g_Uptime++ % 150 == 0) 
    {
        lastPing = g_Uptime;
        g_flag   = 0;
        unsigned char tbuf[10];
        sprintf(tbuf, "{ g_Uptime=%d }", g_Uptime);
        publish(tbuf);
/* //printf("Error:Mqtt disconnect %d....\r\n",errCnt);
				tbuf[0]=errCnt%10+48;
				sprintf(tbuf+1,",%s,flag:%d sta:%x cnt:%d ",gDevInfo.cDeviceId,AT24C08_ReadOneByte(FLASH_FLAG_ADDR),AT24C08_ReadOneByte(FLASH_UPDATE_STATUS_ADDR),AT24C08_ReadOneByte(RESET_CNT_ADDR));
				for (i = strlen(tbuf); i < 102; i++) tbuf[i] = i%10 +48;
        sprintf(msgBuf, "AT+QMTPUBEX=0,0,0,0,\"%s\",%d\r\n", "demo/testMq4Iot", 102);
        SendATCmd(msgBuf, 3000, ">");//为何发布会影响订阅？导致MQTT升级中丢包，不影响http
        usart3_send(tbuf, 102); */

        if (errCnt++ >= 3) {
             //printf("Error:Mqtt disconnect %d....\r\n",errCnt);
            // todo:硬复位4G模块
            // while(1);
        }
    }
    FeedDog();
    // printf("lastReport = %ld  sendInterval= %d !!!Prepare for Data Report!!!!!!\r\n",lastReport,sendInterval);

    if (((0 == g_Uptime % sendInterval)) && (g_Uptime != lastReport) && g_flag == 1) {
        lastPing   = g_Uptime;
        lastReport = g_Uptime;
        g_flag     = 0;
        printf("g_Uptime = %ld  lastPing= %ld !!!Prepare for Data Report!!!!!!\r\n", g_Uptime, lastPing);

        Messagebuf.cBegin        = MESSAGEHEAD;
        Messagebuf.iMessageID    = 1;
        Messagebuf.iFunctionCode = DATA_REPORT;
        FeedDog();
        memcpy(Messagebuf.deviceNO, gDevInfo.cDeviceId, strlen(gDevInfo.cDeviceId) + 1);

        Messagebuf.cTotalPackagesNum  = 1;
        Messagebuf.cCurrentPackageNum = 1;
        if (RequestJsonData(DATA_REPORT, cJsonMessagebuff) == -1) {
            printf("RequestJsonData error\r\n");
            // 内存耗光了，重启
            while (1);
        }

        memcpy(Messagebuf.cJsonMessage, cJsonMessagebuff, strlen((const char *)cJsonMessagebuff) + 1);
        Messagebuf.CRC16 = 0;
        MyRTC_ReadTime(&myrtc_time);
        Messagebuf.uiTimeStamp = myrtc_time.rtc_time_stamp;
        if (MessageOrderToMQTT(&Messagebuf, msgBuf, &ilen) == 0) {
            if (PublishMsg2(cMyTopic, msgBuf, ilen) != 0) {
                printf("send data fail\r\n");
            }
        }
    }
    return 0;
leave:
    for (i = 0; i < 4000; i++) {
        for (j = 0; j < 6000; j++);
    }
    return 0;
}
