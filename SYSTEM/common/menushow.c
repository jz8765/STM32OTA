#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include "OLED.h"
#include "OLED_Data.h"
#include "menushow.h"


/*声明功能函数*/
void Function_11(void);
void Function_12(void);
/*目录组成结构体*/


/*声明所需子目录*/
struct menuItem func01Menu[2];
struct menuItem func02Menu[3];
struct menuItem func03Menu[4];
struct menuItem func04Menu[4];
/*定义母目录，并指定与子目录的关联关系*/
struct menuItem mainMenu[4]=
{
	{4,(char *)"设备信息",NULL,func01Menu,NULL},
	{4,(char *)"传感器信息",NULL,func02Menu,NULL},
	{4,(char *)"Lora信息",NULL,func03Menu,NULL},
	{4,(char *)"服务器信息",NULL,func04Menu,NULL},
};
/*定义子目录，并指定他们的关联关系--设备信息*/
struct menuItem func01Menu[]=
{
	{2,(char *)"Func_11",Function_11,NULL,mainMenu},
	{2,(char *)"Func_12",Function_12,NULL,mainMenu},
};
/*定义子目录，并指定他们的关联关系--传感器信息*/
struct menuItem func02Menu[]=
{
	{3,(char *)"Func_21",NULL,NULL,mainMenu},
	{3,(char *)"Func_22",NULL,NULL,mainMenu},
	{3,(char *)"Func_23",NULL,NULL,mainMenu},
};
/*定义子目录，并指定他们的关联关系--Lora信息*/
struct menuItem func03Menu[]=
{
	{4,(char *)"Func_31",NULL,NULL,mainMenu},
	{4,(char *)"Func_32",NULL,NULL,mainMenu},
	{4,(char *)"Func_33",NULL,NULL,mainMenu},
	{4,(char *)"Func_34",NULL,NULL,mainMenu},
};
/*定义子目录，并指定他们的关联关系*/
struct menuItem func04Menu[]=
{
	{4,(char *)"Func_41",NULL,NULL,mainMenu},
	{4,(char *)"Func_42",NULL,NULL,mainMenu},
	{4,(char *)"Func_43",NULL,NULL,mainMenu},
	{4,(char *)"Func_44",NULL,NULL,mainMenu},
};


struct menuItem *ptrSelectMenu;	/*菜单结构体指针*/
uint8_t g_ucSelectItemNum;		/*此变量是记录当前要显示本级菜单的第几个项目*/
uint8_t g_ucMenuRefreshEn = 1;	/*此变量记录菜单刷新使能*/


void MenuInit()
{
	ptrSelectMenu = mainMenu;/*初始化选择菜单*/
	g_ucSelectItemNum = 0;/**/
}


/*刷新菜单界面*/
void MenuDisp(struct menuItem *ptrSelectMenu)
{
	uint8_t i;
	OLED_Clear();
	for(i=0;i<ptrSelectMenu->menuNum;i++)
	{

		OLED_ShowString(1+i*2,1,(ptrSelectMenu+i)->prtStr,OLED_8X16);
		if(i == g_ucSelectItemNum)/*如果是选择条目，显示选择符号*/
		{
//			LCD_DispStr8x16(1+i*2,120,"C");
			printf("MenuDisp!!!!\r\n");
		}
	}
}

/*
1、在起始界面按下up或者down键进入主菜单，按"OK"键进入主菜单
2、主菜单显示设备信息选项，进入主菜单后按up或者down选择本页条目，按OK键进入条目菜单
3、子菜单界面按ok进入选择子菜单条目，选中条目可以进入，全都不选中则可退出本菜单返回到上级


*/
/*更改菜单选择项目*/
void KeyUP_CallBack(struct menuItem *ptrSelectMenu)
{
	
	if(++g_ucSelectItemNum >= (ptrSelectMenu->menuNum))
	{
		g_ucSelectItemNum = 0;
	}
}
/*执行菜单选择项目*/
void KeyCenter_CallBack(void)
{
	if(((ptrSelectMenu+g_ucSelectItemNum)->fun) != NULL)/*执行对应程序*/
	{
		g_ucMenuRefreshEn = 0;/*禁止菜单刷新*/
		(ptrSelectMenu+g_ucSelectItemNum)->fun();/*执行程序*/
	}
	else if((ptrSelectMenu+g_ucSelectItemNum)->childrenMenu_T != NULL)/*如果此项目有子菜单*/
	{
		ptrSelectMenu = (ptrSelectMenu+g_ucSelectItemNum)->childrenMenu_T;
		g_ucSelectItemNum = 0;
		g_ucMenuRefreshEn = 1;/*允许菜单刷新*/
	}
}
/*退出当前运行项目，返回上级菜单*/
void KeyDown_CallBack(void)
{
	if((ptrSelectMenu+g_ucSelectItemNum)->parentMenu_T != NULL)/*如果此项目有父菜单*/
	{
		ptrSelectMenu = (ptrSelectMenu+g_ucSelectItemNum)->parentMenu_T;
		g_ucSelectItemNum = 0;
		g_ucMenuRefreshEn = 1;/*允许菜单刷新*/
	}
	
}


void Function_11(void)
{
//	LCD_Clear();
//	LCD_DispStr8x16(1,1,"function 11");
}
void Function_12(void)
{
//	LCD_Clear();
//	LCD_DispStr8x16(1,1,"function 12");
}


//	ptrSelectMenu = mainMenu;/*初始化选择菜单*/
//	g_ucSelectItemNum = 0;/**/
























