#include "stm32f10x.h"                  // Device header
#include <stdio.h>

//目录结构体
typedef struct MenuItem  MenuItem_S;
struct MenuItem 
{
	u8 menuNum;//当前菜单条数数
	char *prtStr;//当前项目要显示的内容
	void (*fun)(void);//当前项目对应的功能函数
	MenuItem_S *pChildrenMenu_S;//当前项目的子菜单
	MenuItem_S *pParentMenu_S;//当前项目的父菜单
};


//声明所需子目录
MenuItem_S func01Menu[2];
MenuItem_S func02Menu[3];
MenuItem_S func03Menu[4];

//定义父目录，并指定与子目录的关联关系
MenuItem_S MainMenu[3] = {
		{3,(char*)"Func_01",NULL,func01Menu,NULL},
		{3,(char*)"Func_02",NULL,func02Menu,NULL},
		{3,(char*)"Func_03",NULL,func03Menu,NULL},
};
















