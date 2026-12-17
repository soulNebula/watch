#include "stm32f10x.h"                  // Device header
#include <time.h>

static uint8_t RTC_WaitSynchro_Timeout(uint32_t limit)
{
	uint32_t i;
	for (i = 0; i < limit; i++)
	{
		if (RTC_GetFlagStatus(RTC_FLAG_RSF) == SET) return 1;
	}
	return 0;
}

int MyRTC_Time[] = {2025, 5, 27, 10, 23, 55};	//定义全局的时间数组，数组内容分别为年、月、日、时、分、秒

void MyRTC_SetTime(void);				//函数声明

/**
  * 函    数：RTC初始化
  * 参    数：无
  * 返 回 值：无
  */
/* ===== RTC 时钟初始化（2026-12-17 修复：关机期间 RTC 停走） =====
 * 之前 LSE 起振超时只有 2,000,000 次循环，实测 32.768k 晶振起振约 0.85s，
 * 超时后会回退到 LSI 并写入 0x5A5A。LSI 由 VDD 供电，关机（VDD 掉电）时
 * LSI 停振，备份域又由 VBAT 保持，于是时间被"冻结"在关机那一刻——
 * 开机从这一秒继续走。修复：
 *  1) LSE 起振等待加大到 20,000,000 次（正常起振后立即返回，不增加等待）；
 *  2) 若标记为 0x5A5A（之前回退到了 LSI），重新尝试 LSE，成功后复位备份域
 *     切换回 LSE，并把 RTC 计数值与亮度设置(DR2)恢复，时间不丢；
 *  3) 只有 LSE 确实起不来时才使用 LSI。
 */
#define RTC_LSE_TIMEOUT   20000000u
#define RTC_SYNC_TIMEOUT  2000000u

static uint8_t RTC_LSE_WaitReady(void)
{
	uint32_t t = 0;
	RCC_LSEConfig(RCC_LSE_ON);
	while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) != SET && t++ < RTC_LSE_TIMEOUT);
	return (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == SET);
}

static void RTC_ConfigLSE(uint8_t restore, uint32_t cnt, uint16_t dr2)
{
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
	RCC_RTCCLKCmd(ENABLE);
	RTC_WaitSynchro_Timeout(RTC_SYNC_TIMEOUT);
	RTC_WaitForLastTask();
	RTC_SetPrescaler(32768 - 1);
	RTC_WaitForLastTask();
	if (restore)
	{
		RTC_SetCounter(cnt);
		RTC_WaitForLastTask();
	}
	else
	{
		MyRTC_SetTime();
	}
	BKP_WriteBackupRegister(BKP_DR1, 0xA5A5);
	if (dr2) BKP_WriteBackupRegister(BKP_DR2, dr2);
}

static void RTC_ConfigLSI(uint8_t restore, uint32_t cnt, uint16_t dr2)
{
	uint32_t t = 0;
	RCC_LSICmd(ENABLE);
	while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) != SET && t++ < RTC_SYNC_TIMEOUT);
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
	RCC_RTCCLKCmd(ENABLE);
	RTC_WaitSynchro_Timeout(RTC_SYNC_TIMEOUT);
	RTC_WaitForLastTask();
	RTC_SetPrescaler(40000 - 1);
	RTC_WaitForLastTask();
	if (restore)
	{
		RTC_SetCounter(cnt);
		RTC_WaitForLastTask();
	}
	else
	{
		MyRTC_SetTime();
	}
	BKP_WriteBackupRegister(BKP_DR1, 0x5A5A);
	if (dr2) BKP_WriteBackupRegister(BKP_DR2, dr2);
}

void MyRTC_Init(void)
{
	uint16_t flag, dr2;
	uint32_t cnt;

	/*开启时钟*/
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);		//开启PWR的时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_BKP, ENABLE);		//开启BKP的时钟

	/*备份寄存器访问使能*/
	PWR_BackupAccessCmd(ENABLE);							//使用PWR开启对备份寄存器的访问

	flag = BKP_ReadBackupRegister(BKP_DR1);

	/* 情况1：已配置为 LSE。只需确保 LSE 仍在振荡，不动时间 */
	if (flag == 0xA5A5)
	{
		if (RTC_LSE_WaitReady())
		{
			RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
			RCC_RTCCLKCmd(ENABLE);
			RTC_WaitForLastTask();
			if (!RTC_WaitSynchro_Timeout(RTC_SYNC_TIMEOUT))
			{
				RTC_EnterConfigMode();
				RTC_SetPrescaler(32768 - 1);
				RTC_ExitConfigMode();
				RTC_WaitForLastTask();
			}
			return;
		}
		/* LSE 起不来：只能复位备份域改用 LSI，保留已走的时间 */
	}

	/* 保存现有时间和亮度设置（备份域复位会清掉它们） */
	dr2 = BKP_ReadBackupRegister(BKP_DR2);
	cnt = (flag == 0xA5A5 || flag == 0x5A5A) ? RTC_GetCounter() : 0;

	/* 情况2：首次配置，或之前回退到了 LSI —— 尝试用 LSE */
	if (flag != 0xA5A5 && RTC_LSE_WaitReady())
	{
		if (flag != 0)
		{
			/* RTCSEL 一旦选定就不能改，必须复位备份域释放写锁 */
			RCC_BackupResetCmd(ENABLE);
			RCC_BackupResetCmd(DISABLE);
			PWR_BackupAccessCmd(ENABLE);
			if (!RTC_LSE_WaitReady())
			{
				RTC_ConfigLSI(1, cnt, dr2);
				return;
			}
		}
		RTC_ConfigLSE(flag != 0, cnt, dr2);
		return;
	}

	/* 情况3：LSE 不可用，使用 LSI */
	if (flag == 0xA5A5 || flag == 0x5A5A)
	{
		RCC_BackupResetCmd(ENABLE);
		RCC_BackupResetCmd(DISABLE);
		PWR_BackupAccessCmd(ENABLE);
		RTC_ConfigLSI(1, cnt, dr2);
	}
	else
	{
		RTC_ConfigLSI(0, cnt, dr2);
	}
}

//如果LSE无法起振导致程序卡死在初始化函数中
//可将初始化函数替换为下述代码，使用LSI当作RTCCLK
//LSI无法由备用电源供电，故主电源掉电时，RTC走时会暂停
/* 
void MyRTC_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_BKP, ENABLE);
	
	PWR_BackupAccessCmd(ENABLE);
	
	if (BKP_ReadBackupRegister(BKP_DR1) != 0xA5A5)
	{
		RCC_LSICmd(ENABLE);
		while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) != SET);
		
		RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
		RCC_RTCCLKCmd(ENABLE);
		
		RTC_WaitForSynchro();
		RTC_WaitForLastTask();
		
		RTC_SetPrescaler(40000 - 1);
		RTC_WaitForLastTask();
		
		MyRTC_SetTime();
		
		BKP_WriteBackupRegister(BKP_DR1, 0xA5A5);
	}
	else
	{
		RCC_LSICmd(ENABLE);				//即使不是第一次配置，也需要再次开启LSI时钟
		while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) != SET);
		
		RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
		RCC_RTCCLKCmd(ENABLE);
		
		RTC_WaitForSynchro();
		RTC_WaitForLastTask();
	}
}*/

/**
  * 函    数：RTC设置时间
  * 参    数：无
  * 返 回 值：无
  * 说    明：调用此函数后，全局数组里时间值将刷新到RTC硬件电路
  */
void MyRTC_SetTime(void)
{
	time_t time_cnt;		//定义秒计数器数据类型
	struct tm time_date;	//定义日期时间数据类型
	
	time_date.tm_year = MyRTC_Time[0] - 1900;		//将数组的时间赋值给日期时间结构体
	time_date.tm_mon = MyRTC_Time[1] - 1;
	time_date.tm_mday = MyRTC_Time[2];
	time_date.tm_hour = MyRTC_Time[3];
	time_date.tm_min = MyRTC_Time[4];
	time_date.tm_sec = MyRTC_Time[5];
	time_date.tm_isdst = 0;
	
	time_cnt = mktime(&time_date) - 8 * 60 * 60;	//调用mktime函数，将日期时间转换为秒计数器格式
													//- 8 * 60 * 60为东八区的时区调整
	
	RTC_SetCounter(time_cnt);						//将秒计数器写入到RTC的CNT中
	RTC_WaitForLastTask();							//等待上一次操作完成
}

/**
  * 函    数：RTC读取时间
  * 参    数：无
  * 返 回 值：无
  * 说    明：调用此函数后，RTC硬件电路里时间值将刷新到全局数组
  */
void MyRTC_ReadTime(void)
{
	time_t time_cnt;		//定义秒计数器数据类型
	struct tm time_date;	//定义日期时间数据类型
	
	time_cnt = RTC_GetCounter() + 8 * 60 * 60;		//读取RTC的CNT，获取当前的秒计数器
													//+ 8 * 60 * 60为东八区的时区调整
	
	time_date = *localtime(&time_cnt);				//使用localtime函数，将秒计数器转换为日期时间格式
	
	MyRTC_Time[0] = time_date.tm_year + 1900;		//将日期时间结构体赋值给数组的时间
	MyRTC_Time[1] = time_date.tm_mon + 1;
	MyRTC_Time[2] = time_date.tm_mday;
	MyRTC_Time[3] = time_date.tm_hour;
	MyRTC_Time[4] = time_date.tm_min;
	MyRTC_Time[5] = time_date.tm_sec;
}
