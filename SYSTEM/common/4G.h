#ifndef _4G_H_
#define _4G_H_
#include "sys.h"
extern uint16_t Init_4G(void);
char* SendATCmd(char* cmdBuff, int timeout, char* expStr);

int PublishMsg(char* topic, char* msg);
int PublishLiquidInfo(float val, char* topic);
int LoginOnServer(char* topic);

void Open_4G_Device(void);
void Reset_4G_Device(void);











#endif
