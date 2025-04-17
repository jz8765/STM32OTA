#ifndef _LORA_H_
#define _LORA_H_

#include "config.h"

char* SendCmdToLora(char* cmd);
int SendDataToLora(char *SendData);
char* ReceDataFromLora(void);
int DefaultLoraDevice(LoraCfg *pLoraCfg);
int SetLORASpeed(LoraCfg *pLoraCfg);
int ReadLORAVersion(LoraCfg *pLoraCfg);
int SetLORAPower(LoraCfg *pLoraCfg);
int ReadLORAPower(LoraCfg *pLoraCfg);



#endif
