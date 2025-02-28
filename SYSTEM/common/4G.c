#include "4G.h"
#include "uart.h"
#include "sys.h"
#include <stdio.h>
#include <string.h>

uint16_t Init_4G(void)
{
	char cmdBuff[128] = {0};
	int iLen = 0;
	sprintf(cmdBuff, "ATI\r\n");
	iLen = usart3_send((unsigned char*)cmdBuff, strlen(cmdBuff));
	//printf("%s:%d sendLen:%d\n",__func__,__LINE__,iLen);
	return 0;
}
