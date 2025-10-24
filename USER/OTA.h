// 设置FLASH保存地址(必须为偶数，且其值要大于本代码所占用FLASH的大小)
// Bootloader 程序空间100k
/* 第一个APP的起始位置 IAP程序空间留有(100k)每一个APP大小为100K 目前未用*/
//#define FLASH_APP1_ADDR	0X08005000
/* 第二个APP的起始位置，目前使用72k */

#define FLASH_APP2_ADDR	0X08020000
/* APP_FLAG存储起始位置距离上一个153k字节 */
#define FLASH_FLAG_ADDR	0X03D0 //For 24C08 0X0800 //使用24c64里的一个字节
#define RESET_CNT_ADDR	0X03E0 //For 24C08 0X0801 //记录连续复位次数防止升级意外失败导致频繁重启，达到9次以后，重新由OTA控制运行。
// Bootloader 程序起始地址，目前占用空间72k 2025.9.20
#define START_ADDRESS 0x08000000 // 内部FLASH 32bit起始区域128kB
//#define OTA_START_ADDRESS 0x0803E800 // 内部FLASH 32
//#define Flag_Size 5

#define UPDATE_FLAG_ADDR FLASH_FLAG_ADDR
#define FLASH_UPDATE_FLAG_ADDR FLASH_FLAG_ADDR //0x0800 // 升级标志字节地址（24C64）
#define FLASH_UPDATE_STATUS_ADDR 0x03D2 // for 24C08  0x0802 // 升级状态字节地址（24C64）
//#define OTA_SIZE_ADDR	0X03D8 //4个字节
//#define APP_SIZE_ADDR	0X03DC //4个字节
//#define DOWNLOAD_BUFF_ADDR 0x08060000 // 下载区地址128k
#define BACKUP_FLAG_ADDR 0x08050000 // 备份区地址128k
#define RUN_FLAG_ADDR    0x08020000 // 运行区地址
#define CLIENTID_FLASH_ADDR    0x0801D000 // clientID在FLASH中的地址

// 升级标志码
#define WANT_UPADTE      0x01
// 升级状态码
#define UPDATE_OK      0x01
#define UPDATE_FAIL    0xE0
#define UPDATE_ERASE   0xE5
#define UPDATE_COPY    0xE6
#define UPDATE_FE      0xFE

extern int CheckUpdate(unsigned char* pReplyBuffer, int iReplyBufLen);
