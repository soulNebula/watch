#include "stm32f10x.h"                  // Device header
#include "OLED.h"
#include "MyRTC.h"                                                                                                                                                                                                     
#include "Key.h"
#include "LED.h"
#include "SetTime.h"
#include "menu.h"
#include "Delay.h"
#include <math.h>
#include "dino.h"
#include "AD.h"
#include <stdlib.h>
#include <stdio.h>
#include "stm32f10x_bkp.h"
#include "stm32f10x_pwr.h"

uint8_t Alarm_En, Alarm_Hour, Alarm_Min;


uint8_t KeyNum;

void Peripheral_Init(void)
{
	uint16_t bright;
	MyRTC_Init();
	Key_Init();
	LED_Init();
	AD_Init();
	bright = BKP_ReadBackupRegister(BKP_DR2);
	if (bright == 0) bright = 0xCF;
	OLED_SetBrightness((uint8_t)bright);
	Alarm_En = 0;
	Alarm_Hour = 7;
	Alarm_Min = 0;
}



/*----------------------------------首页时钟-------------------------------------*/

uint16_t ADValue;
float VBAT;
int Battery_Capacity;
float VDDA;            /* measured 3V3 rail (ADC reference) */
uint16_t Vref_Raw;      /* raw VREFINT sample */
#define VBAT_DIV  1.196f /* calibrated 2025-11-29: battery 3.37V (DMM) vs 2.817V at ADC pin */

void Show_Battery(void)
{
	static uint16_t sample_cnt = 0;
	int sum = 0;
	uint16_t vref;
	float vdda;
	if ((sample_cnt++ % 100) == 0)
	{
		GPIO_ResetBits(GPIOB, GPIO_Pin_12);
		Delay_us(20);
		for(int i=0;i<3000;i++)
		{
			ADValue=AD_GetValue();
			sum+=ADValue;
		}
		GPIO_SetBits(GPIOB, GPIO_Pin_12);
		ADValue=sum/3000;
		/* work out the real ADC reference (VDDA) from the internal 1.20V reference */
		vref = AD_GetVrefint();
		Vref_Raw = vref;
		vdda = (vref > 0) ? (1.20f * 4095.0f / (float)vref) : 3.3f;
		VDDA = vdda;
		VBAT=(float)ADValue/4095.0f*vdda*VBAT_DIV;
		Battery_Capacity=(int)((VBAT-3.0f)*100.0f/1.2f);
		if(Battery_Capacity<0)Battery_Capacity=0;
		if(Battery_Capacity>100)Battery_Capacity=100;
	}
	
	//OLED_ShowNum(64,0,ADValue,4,OLED_6X8);
	//OLED_Printf(64,8,OLED_6X8,"VBAT:%.2f",VBAT);
	OLED_ShowNum(85,4,Battery_Capacity,3,OLED_6X8);
	OLED_ShowChar(103,4,'%',OLED_6X8);
	
	if(Battery_Capacity==100)OLED_ShowImage(110,0,16,16,Battery);
	else if(Battery_Capacity>=10&&Battery_Capacity<100)
	{
		OLED_ShowImage(110,0,16,16,Battery);
		OLED_ClearArea((112+Battery_Capacity/10),5,(10-Battery_Capacity/10),6);
		OLED_ClearArea(85,4,6,8);
	}
	
	else
	{
		OLED_ShowImage(110,0,16,16,Battery);
		OLED_ClearArea(112,5,10,6);
		OLED_ClearArea(85,4,12,8);
	}
};

void Show_Clock_UI(void)
{
	Show_Battery();
	MyRTC_ReadTime();
	OLED_Printf(0,0,OLED_6X8,"%d-%d-%d",MyRTC_Time[0],MyRTC_Time[1],MyRTC_Time[2]);
	OLED_Printf(16,16,OLED_12X24,"%02d:%02d:%02d",MyRTC_Time[3],MyRTC_Time[4],MyRTC_Time[5]);
	OLED_ShowString(0,48,"菜单",OLED_8X16);
	OLED_ShowString(96,48,"设置",OLED_8X16);
}

int clkflag=1;

int First_Page_Clock(void)
{
	while(1)
	{
		KeyNum=Key_GetNum();

		if(KeyNum==1)//上一项
		{
			clkflag--;
			if(clkflag<=0)clkflag=2;
		}
		else if(KeyNum==2)//下一项
		{
			clkflag++;
			if(clkflag>=3)clkflag=1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			return clkflag;
		}
		
		else if(KeyNum==4)
		{
			GPIO_ResetBits(GPIOB, GPIO_Pin_13);
			GPIO_SetBits(GPIOB, GPIO_Pin_12);
		};
		switch(clkflag)
		{
			case 1:
				Show_Clock_UI();
				OLED_ReverseArea(0,48,32,16);
				OLED_Update();
				break;
			
			case 2:
				Show_Clock_UI();
				OLED_ReverseArea(96,48,32,16);
				OLED_Update();
				break;
		}
	}
}

/*----------------------------------设置界面-------------------------------------*/

void Show_SettingPage_UI(void)
{
	OLED_ShowImage(0,0,16,16,Return);
	OLED_ShowString(0,16,"日期时间设置",OLED_8X16);	OLED_ShowString(0,32,"Brightness",OLED_6X8);
}

int setflag=1;
int SettingPage(void)
{
	while(1)
	{
		KeyNum=Key_GetNum();
		uint8_t setflag_temp=0;
		if(KeyNum==1)//上一项
		{
			setflag--;
			if(setflag<=0)setflag=3;
		}
		else if(KeyNum==2)//下一项
		{
			setflag++;
			if(setflag>=4)setflag=1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			setflag_temp=setflag;
		}
		
		if(setflag_temp==1){return 0;}
		else if(setflag_temp==2){SetTime();}
		else if(setflag_temp==3){BrightnessSetting();}
		
		switch(setflag)
		{
			case 1:
				Show_SettingPage_UI();
				OLED_ReverseArea(0,0,16,16);
				OLED_Update();
				break;
			
			case 2:
				Show_SettingPage_UI();
				OLED_ReverseArea(0,16,96,16);
				OLED_Update();
				break;

			case 3:
				Show_SettingPage_UI();
				OLED_ReverseArea(0,32,64,16);
				OLED_Update();
				break;
		}
	}
}

/*----------------------------------滑动菜单界面-------------------------------------*/

uint8_t pre_selection;//上次选择的选项
uint8_t target_selection;//目标选项
uint8_t x_pre=48;//上次选项的x坐标
uint8_t Speed=4;//速度
uint8_t move_flag;//开始移动的标志位，1表示开始移动，0表示停止移动

static const uint8_t MenuIconMap[8]={0,1,8,2,4,9,10,5};
static const uint8_t *Menu_Icon(int16_t idx)
{
	if(idx<0 || idx>7) return Menu_Graph[7];
	return Menu_Graph[MenuIconMap[idx]];
}

void Menu_Animation(void)
{
	OLED_Clear();
	OLED_ShowImage(42,10,44,44,Frame);
	
	if(pre_selection<target_selection)
	{
		x_pre-=Speed;
		if(x_pre==0)
		{
			pre_selection++;
			move_flag=0;
			x_pre=48;
		}
	}
	
	if(pre_selection>target_selection)
	{
		x_pre+=Speed;
		if(x_pre==96)
		{
			pre_selection--;
			move_flag=0;
			x_pre=48;
		}
	}
	
	if(pre_selection>=1)
	{
		OLED_ShowImage(x_pre-48,16,32,32,Menu_Icon(pre_selection-1));
	}
	
	if(pre_selection>=2)
	{
		OLED_ShowImage(x_pre-96,16,32,32,Menu_Icon(pre_selection-2));
	}
	
	OLED_ShowImage(x_pre,16,32,32,Menu_Icon(pre_selection));
	OLED_ShowImage(x_pre+48,16,32,32,Menu_Icon(pre_selection+1));
	OLED_ShowImage(x_pre+96,16,32,32,Menu_Icon(pre_selection+2));
	
	OLED_Update();
}

void Set_Selection(uint8_t move_flag,uint8_t Pre_Selection,uint8_t Target_Selection)
{
	if(move_flag==1)
	{
		pre_selection=Pre_Selection;
		target_selection=Target_Selection;
		
	}
	Menu_Animation();
}

void MenuToFunction(void)
{
	for(uint8_t i=0;i<=6;i++)
	{
		OLED_Clear();
			if(pre_selection>=1)
		{
			OLED_ShowImage(x_pre-48,16+8*i,32,32,Menu_Icon(pre_selection-1));
		}
		
		
		OLED_ShowImage(x_pre,16+8*i,32,32,Menu_Icon(pre_selection));
		OLED_ShowImage(x_pre+48,16+8*i,32,32,Menu_Icon(pre_selection+1));
		
		OLED_Update();
	}
	
}


uint8_t menu_flag=1;
int Menu(void)
{
	move_flag=1;
	uint8_t DirectFlag=2;//置1：移动到上一项；置2：移动到下一项
	while(1)
	{
		KeyNum=Key_GetNum();
		uint8_t menu_flag_temp=0;
		if(KeyNum==1)//上一项
		{
			DirectFlag=1;
			move_flag=1;
			menu_flag--;
			if(menu_flag<=0)menu_flag=8;
		}
		else if(KeyNum==2)//下一项
		{
			DirectFlag=2;
			move_flag=1;
			menu_flag++;
			if(menu_flag>=9)menu_flag=1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			menu_flag_temp=menu_flag;
		}
		
		if(menu_flag_temp==1){return 0;}
		else if(menu_flag_temp==2){MenuToFunction();StopWatch();}
		else if(menu_flag_temp==3){MenuToFunction();Alarm();}
		else if(menu_flag_temp==4){MenuToFunction();LED();}
		else if(menu_flag_temp==5){MenuToFunction();Game();}
		else if(menu_flag_temp==6){MenuToFunction();Calendar();}
		else if(menu_flag_temp==7){MenuToFunction();Calculator();}
		else if(menu_flag_temp==8){MenuToFunction();SettingPage();}
			

			if(menu_flag==1)
			{
				if(DirectFlag==1)Set_Selection(move_flag,1,0);
				else if(DirectFlag==2)Set_Selection(move_flag,0,0);
			}
			
			else
			{
				if(DirectFlag==1)Set_Selection(move_flag,menu_flag,menu_flag-1);
				else if(DirectFlag==2)Set_Selection(move_flag,menu_flag-2,menu_flag-1);
			}
	}
}

/*----------------------------------秒表-------------------------------------*/

uint8_t hour,min,sec;
void Show_StopWatch_UI(void)
{
	OLED_ShowImage(0,0,16,16,Return);
	OLED_Printf(32,20,OLED_8X16,"%02d:%02d:%02d",hour,min,sec);
	OLED_ShowString(8,44,"开始",OLED_8X16);
	OLED_ShowString(48,44,"停止",OLED_8X16);
	OLED_ShowString(88,44,"清除",OLED_8X16);
}

uint8_t start_timing_flag;//1：开始，0：停止
void StopWatch_Tick(void)
{
	static uint16_t Count;
	Count++;
	if(Count>=1000)
	{
		Count=0;
			if(start_timing_flag==1)
		{
			sec++;
			if(sec>=60)
			{
				sec=0;
				min++;
				if(min>=60)
				{
					min=0;
					hour++;
					if(hour>99)hour=0;
				}
			}
		}
	}
	
}


uint8_t stopwatch_flag=1;
int StopWatch(void)
{
	while(1)
	{
		KeyNum=Key_GetNum();
		uint8_t stopwatch_flag_temp=0;
		if(KeyNum==1)//上一项
		{
			stopwatch_flag--;
			if(stopwatch_flag<=0)stopwatch_flag=4;
		}
		else if(KeyNum==2)//下一项
		{
			stopwatch_flag++;
			if(stopwatch_flag>=5)stopwatch_flag=1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			stopwatch_flag_temp=stopwatch_flag;
		}
		
		if(stopwatch_flag_temp==1){return 0;}
		
		
		switch(stopwatch_flag)
		{
			case 1:
				Show_StopWatch_UI();
				OLED_ReverseArea(0,0,16,16);
				OLED_Update();
				break;
			
			case 2:
				Show_StopWatch_UI();
				start_timing_flag=1;
				OLED_ReverseArea(8,44,32,16);
				OLED_Update();
				break;
			
			case 3:
				Show_StopWatch_UI();
				start_timing_flag=0;
				OLED_ReverseArea(48,44,32,16);
				OLED_Update();
				break;
			
			case 4:
				Show_StopWatch_UI();
				start_timing_flag=0;
				hour=min=sec=0;
				OLED_ReverseArea(88,44,32,16);
				OLED_Update();
				break;
		}
	}
}

/*----------------------------------手电筒-------------------------------------*/

void Show_LED_UI(void)
{
	OLED_ShowImage(0,0,16,16,Return);
	OLED_ShowString(20,20,"OFF",OLED_12X24);
	OLED_ShowString(72,20,"ON",OLED_12X24);
}

uint8_t led_flag=1;
int LED(void)
{
	while(1)
	{
		KeyNum=Key_GetNum();
		uint8_t led_flag_temp=0;
		if(KeyNum==1)//上一项
		{
			led_flag--;
			if(led_flag<=0)led_flag=3;
		}
		else if(KeyNum==2)//下一项
		{
			led_flag++;
			if(led_flag>=4)led_flag=1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			led_flag_temp=led_flag;
		}
		
		if(led_flag_temp==1){return 0;}
		
		
		switch(led_flag)
		{
			case 1:
				Show_LED_UI();
				OLED_ReverseArea(0,0,16,16);
				OLED_Update();
				break;
			
			case 2:
				Show_LED_UI();
				LED_OFF();
				OLED_ReverseArea(20,20,36,24);
				OLED_Update();
				break;
			
			case 3:
				Show_LED_UI();
				LED_ON();
				OLED_ReverseArea(72,20,24,24);
				OLED_Update();
				break;
			
		
		}
	}
}

/*----------------------------------MPU6050-------------------------------------*/

int16_t ax,ay,az,gx,gy,gz;//MPU6050测得的三轴加速度和角速度
float roll_g,pitch_g,yaw_g;//陀螺仪解算的欧拉角
float roll_a,pitch_a;//加速度计解算的欧拉角
float a=0.9;//互补滤波器系数
/* MPU6050 / Emoji / Gradienter pages removed (MPU6050 not populated on this board).
   double pi is kept because dino.c uses it. */
double pi=3.1415927;

/*----------------------------------游戏-------------------------------------*/

void Show_Game_UI(void)
{
	OLED_ShowImage(0,0,16,16,Return);
	OLED_ShowString(0,16,"谷歌小恐龙",OLED_8X16);
}

uint8_t game_flag=1;
int Game(void)
{
	while(1)
	{
		KeyNum=Key_GetNum();
		uint8_t game_flag_temp=0;
		if(KeyNum==1)//上一项
		{
			game_flag--;
			if(game_flag<=0)game_flag=2;
		}
		else if(KeyNum==2)//下一项
		{
			game_flag++;
			if(game_flag>=3)game_flag=1;
		}
		else if(KeyNum==3)//确认
		{
			OLED_Clear();
			OLED_Update();
			game_flag_temp=game_flag;
		}
		
		if(game_flag_temp==1){return 0;}
		else if(game_flag_temp==2){DinoGame_Pos_Init();DinoGame_Animation();}
		
		switch(game_flag)
		{
			case 1:
				Show_Game_UI();
				OLED_ReverseArea(0,0,16,16);
				OLED_Update();
				break;
			
			case 2:
				Show_Game_UI();
				LED_OFF();
				OLED_ReverseArea(0,16,80,16);
				OLED_Update();
				break;
			
			
		
		}
	}
}

/*----------------------------------动态表情包-------------------------------------*/

/*----------------------------------水平仪-------------------------------------*/

/*----------------------------------新增功能-------------------------------------*/

int Alarm(void)
{
	uint8_t flag = 1;
	while (1)
	{
		KeyNum = Key_GetNum();
		if (KeyNum == 1)
		{
			flag++;
			if (flag >= 4) flag = 1;
		}
		else if (KeyNum == 2)
		{
			if (flag == 1)
			{
				Alarm_Hour++;
				if (Alarm_Hour >= 24) Alarm_Hour = 0;
			}
			else if (flag == 2)
			{
				Alarm_Min++;
				if (Alarm_Min >= 60) Alarm_Min = 0;
			}
			else if (flag == 3)
			{
				Alarm_En = !Alarm_En;
			}
		}
		else if (KeyNum == 3)
		{
			return 0;
		}

		OLED_Clear();
		OLED_Printf(0, 0, OLED_8X16, "Alarm %s", Alarm_En ? "ON" : "OFF");
		OLED_Printf(0, 20, OLED_12X24, "%02d:%02d", Alarm_Hour, Alarm_Min);
		OLED_ShowString(0, 48, "Key2:Set Key3:Back", OLED_6X8);
		OLED_ReverseArea(0, (flag - 1) * 20, 80, 20);
		OLED_Update();
	}
}

void Alarm_Tick(void)
{
	static uint16_t cnt = 0;          /* 1ms -> 1s divider for time compare */
	static uint16_t duration = 0;     /* remaining ms of the alarm, 10000 = 10s */
	static uint8_t  pwm_cnt = 0;      /* 100Hz software PWM phase (10 steps) */
	static uint8_t  level = 0;        /* brightness 0..10 (0 = off, 10 = full) */
	static uint8_t  level_dir = 1;    /* 1 = fading in, 0 = fading out */
	static uint8_t  level_div = 0;    /* brightness update divider */
	uint32_t t;
	uint8_t h, m, sec;

	/* ---- 1ms level: breathing light on PB15 (flashlight LED, active low) ----
	   100Hz software PWM: 10 steps per 10ms frame, brightness ramps 0->10->0
	   in about 0.8s, so it looks like a breathing indicator instead of a buzzer. */
	if (duration > 0)
	{
		duration--;

		if (pwm_cnt < level) GPIO_ResetBits(GPIOB, GPIO_Pin_15);   /* LED on  */
		else                 GPIO_SetBits(GPIOB, GPIO_Pin_15);     /* LED off */
		if (++pwm_cnt >= 10) pwm_cnt = 0;

		if (++level_div >= 40)                   /* update brightness every 40ms */
		{
			level_div = 0;
			if (level_dir)
			{
				if (++level >= 10) { level = 10; level_dir = 0; }
			}
			else
			{
				if (level == 0)    { level_dir = 1; level = 1; }
				else               { level--; }
			}
		}

		if (duration == 0)
		{
			level = 0; level_dir = 1; level_div = 0; pwm_cnt = 0;
			LED_OFF();
		}
	}

	/* ---- 1s level: compare RTC time with alarm time ---- */
	if (++cnt < 1000) return;
	cnt = 0;

	t = RTC_GetCounter() + 8 * 3600;
	h = (t / 3600) % 24;
	m = (t / 60) % 60;
	sec = t % 60;

	if (Alarm_En && h == Alarm_Hour && m == Alarm_Min && sec < 2 && duration == 0)
	{
		duration = 10000;
	}
}

static int WeekDay(int y, int m, int d)
{
	int K, J, h;
	if (m < 3) { m += 12; y--; }
	K = y % 100;
	J = y / 100;
	h = (d + 13 * (m + 1) / 5 + K + K / 4 + J / 4 + 5 * J) % 7;
	return (h + 5) % 7;
}

static int DaysOfMonth(int y, int m)
{
	static const int days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
	if (m < 1 || m > 12) return 31;
	if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
	return days[m - 1];
}

int Calendar(void)
{
	static int cal_y = 0;
	static int cal_m = 0;
	int w, dim, d, pos, x, y;
	char buf[8];

	if (cal_y == 0)
	{
		MyRTC_ReadTime();
		cal_y = MyRTC_Time[0];
		cal_m = MyRTC_Time[1];
	}

	while (1)
	{
		KeyNum = Key_GetNum();
		if (KeyNum == 1)
		{
			cal_m--;
			if (cal_m < 1) { cal_m = 12; cal_y--; }
		}
		else if (KeyNum == 2)
		{
			cal_m++;
			if (cal_m > 12) { cal_m = 1; cal_y++; }
		}
		else if (KeyNum == 3)
		{
			return 0;
		}

		OLED_Clear();
		OLED_Printf(0, 0, OLED_6X8, "%d-%02d", cal_y, cal_m);
		OLED_ShowString(0, 8, "Mo Tu We Th Fr Sa Su", OLED_6X8);
		w = WeekDay(cal_y, cal_m, 1);
		dim = DaysOfMonth(cal_y, cal_m);
		for (d = 1; d <= dim; d++)
		{
			pos = w + d - 1;
			x = (pos % 7) * 18;
			y = 16 + (pos / 7) * 8;
			if (cal_y == MyRTC_Time[0] && cal_m == MyRTC_Time[1] && d == MyRTC_Time[2])
			{
				OLED_ReverseArea(x, y, 16, 8);
			}
			sprintf(buf, "%02d", d);
			OLED_ShowString(x, y, buf, OLED_6X8);
		}
		OLED_Update();
	}
}

static float Calc_Eval(char *expr)
{
	char *op = 0;
	char *p;
	float a, b, r = 0;
	char save;

	for (p = expr; *p; p++)
	{
		if (*p == '+' || *p == '-' || *p == '*' || *p == '/')
		{
			op = p;
			break;
		}
	}
	if (op == 0) return atof(expr);
	save = *op;
	*op = 0;
	a = atof(expr);
	*op = save;
	b = atof(op + 1);
	if (save == '+') r = a + b;
	else if (save == '-') r = a - b;
	else if (save == '*') r = a * b;
	else if (save == '/' && b != 0) r = a / b;
	return r;
}

/* Format a float result without newlib's floating point printf support
   (that pulls in ~2-3 KB of flash). Prints "=" + integer part, plus two
   decimals when the value is not a whole number - same look as "%g". */
static void OLED_ShowFloat2(int16_t X, int16_t Y, float v)
{
	char buf[20];
	char tmp[12];
	int n = 0, t = 0, neg = 0;
	unsigned long scaled, ip, fp;

	if (v < 0) { neg = 1; v = -v; }
	if (v > 999999.0f) v = 999999.0f;
	scaled = (unsigned long)(v * 100.0f + 0.5f);
	ip = scaled / 100UL;
	fp = scaled % 100UL;

	buf[n++] = '=';
	if (neg && scaled) buf[n++] = '-';
	if (ip == 0) tmp[t++] = '0';
	while (ip) { tmp[t++] = (char)('0' + (int)(ip % 10UL)); ip /= 10UL; }
	while (t) buf[n++] = tmp[--t];
	if (fp)
	{
		buf[n++] = '.';
		buf[n++] = (char)('0' + (int)(fp / 10UL));
		buf[n++] = (char)('0' + (int)(fp % 10UL));
	}
	buf[n] = 0;
	OLED_ShowString(X, Y, buf, OLED_6X8);
}

int Calculator(void)
{
	static const char key[16] = {'7','8','9','/','4','5','6','*','1','2','3','-','C','0','=','+'};
	uint8_t cursor = 0;
	char expr[16] = {0};
	float result = 0;
	uint8_t len = 0;
	int i, x, y;
	char c;

	while (1)
	{
		KeyNum = Key_GetNum();
		if (KeyNum == 1)
		{
			c = key[cursor];
			if (c == 'C') { len = 0; expr[0] = 0; result = 0; }
			else if (c == '=') { result = Calc_Eval(expr); }
			else if (len < 14) { expr[len++] = c; expr[len] = 0; }
		}
		else if (KeyNum == 2)
		{
			cursor++;
			if (cursor >= 16) cursor = 0;
		}
		else if (KeyNum == 3)
		{
			return 0;
		}

		OLED_Clear();
		OLED_Printf(0, 0, OLED_6X8, "%s", expr);
		OLED_ShowFloat2(0, 8, result);
		for (i = 0; i < 16; i++)
		{
			x = (i % 4) * 32;
			y = 20 + (i / 4) * 10;
			OLED_ShowChar(x, y, key[i], OLED_6X8);
			if (i == cursor) OLED_ReverseArea(x, y, 6, 8);
		}
		OLED_ShowString(0, 56, "K2:Move K1:OK K3:Back", OLED_6X8);
		OLED_Update();
	}
}

int BrightnessSetting(void)
{
	static const uint8_t levels[5] = {0x40, 0x70, 0x9F, 0xCF, 0xFF};
	uint16_t cur;
	uint8_t level = 4;
	int i;

	cur = BKP_ReadBackupRegister(BKP_DR2);
	if (cur == 0) cur = 0xCF;
	for (i = 0; i < 5; i++)
	{
		if (levels[i] == cur) level = i;
	}

	while (1)
	{
		KeyNum = Key_GetNum();
		if (KeyNum == 1)
		{
			if (level < 4) level++;
		}
		else if (KeyNum == 2)
		{
			if (level > 0) level--;
		}
		else if (KeyNum == 3)
		{
			OLED_SetBrightness(levels[level]);
			PWR_BackupAccessCmd(ENABLE);
			BKP_WriteBackupRegister(BKP_DR2, levels[level]);
			return 0;
		}

		OLED_Clear();
		OLED_Printf(0, 0, OLED_8X16, "Brightness %d", level + 1);
		OLED_ShowString(0, 24, "K1:+ K2:- K3:OK", OLED_6X8);
		OLED_Update();
	}
}
