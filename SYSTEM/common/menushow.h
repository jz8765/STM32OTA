#ifndef __MENUSHOW_H
#define __MENUSHOW_H
#include "stm32f10x.h"                  // Device header


struct menuItem
{
	uint8_t menuNum;					/*当前菜单条目数*/
	char *prtStr;						/*当前项目要显示的内容*/
	void (*fun)(void);					/*当前项目对应的功能函数*/
	struct menuItem *childrenMenu_T;	/*当前项目的子菜单*/
	struct menuItem *parentMenu_T;		/*当前项目的父菜单*/
};


void MenuInit();
/*刷新菜单界面*/
void MenuDisp(struct menuItem *ptrSelectMenu);





#endif
