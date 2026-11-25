#ifndef __MENU_H
#define __MENU_H

void Peripheral_Init(void);
void Show_Clock_UI(void);
int First_Page_Clock(void);
int SettingPage(void);
int Menu(void);
void StopWatch_Tick(void);
void Alarm_Tick(void);
int StopWatch(void);
int LED(void);
int MPU6050(void);
int Game(void);
int Alarm(void);
int Calendar(void);
int Calculator(void);
int BrightnessSetting(void);
int Emoji(void);
int Gradienter(void);
#endif