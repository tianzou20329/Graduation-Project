#include "sys.h"
#include "adc.h"
#include "delay.h"
#include "ds18b20.h"
#include "timer.h"
#include "gpio.h"
#include "oled.h"
#include "usart1.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#define FLASH_SAVE_ADDR  ((u32)0x0800F000)  				//设置FLASH 保存地址(必须为偶数)
#define RX_BUF_SIZE  64
uint8_t usart1_rx_buf[RX_BUF_SIZE];
uint8_t usart1_rx_index = 0;
unsigned int mode = 0;               //0是日间模式，1是夜间模式,2是自动模式
unsigned char temperature=0;
unsigned int  light=0;
unsigned int  i;
unsigned char setTempValue=55;        //温度设置值
unsigned char setLightValue=65;       //光照设置值
extern unsigned char usart1_rx_complete;
extern char Usart1RecBuf[USART1_RXBUFF_SIZE];
extern unsigned int RxCounter;
bool usart_send_flag = 0;
bool shuaxin  = 0;
bool shanshuo = 0;
bool sendFlag = 1;
unsigned char setn=0;//记录设置键按下的次数

void STM32_FlashWriteData(void)  //STM32 Flash写入数据
{
	u16 temp_buf[3];
	temp_buf[0] = setTempValue;
	temp_buf[2] = setLightValue;
	STMFLASH_Write(FLASH_SAVE_ADDR + 0x60,temp_buf,3); //存入数据
	delay_ms(100);
}

void STM32_FlashReadData(void)  //STM32 Flash读出数据
{
	u16 temp_buf[3];
	STM32F10x_Read(FLASH_SAVE_ADDR + 0x60,temp_buf,3); //读出数据
	setTempValue   = temp_buf[0];
	setLightValue = temp_buf[2];
	delay_ms(100);
}

void STM32_FlashCheck(void)  // 检查是否是新的单片机，是的话清空存储区，否则保留
{
	u8 comper_str[6];
	STM32F10x_Read(FLASH_SAVE_ADDR + 0x10,(u16*)comper_str,5);
	comper_str[5] = '\0';
	if(strstr((char *)comper_str,"FDYDZ") == NULL)  //新的单片机
	{
		 STMFLASH_Write(FLASH_SAVE_ADDR + 0x10,(u16*)"FDYDZ",5); //写入“FDYDZ”，方便下次校验
		 delay_ms(50);
		 STM32_FlashWriteData();
	}
	STM32_FlashReadData();
	delay_ms(100);
}

void displayLight(void)//显示光照
{
	u16 test_adc=0;
	//获取光线值
	test_adc = Get_Adc_Average(ADC_Channel_8,10);//读取通道9的5次AD平均值
	light = test_adc*99/4096;//转换成0-99百分比
	light = light >= 99? 99: light;//最大只能到百分之99
	OLED_ShowChar(2,5,light/10+'0'); 
	OLED_ShowChar(2,6,light%10+'0');
}

void displayTemperature(void)//显示温度
{
	temperature=ReadTemperature();
	if(temperature!=0)
	{
	OLED_ShowChar(3,6,temperature/10+'0'); 
	OLED_ShowChar(3,7,temperature%10+'0');
	}
}

void keyscan(void)
{
	if(KEY1==0)
	{
		delay_ms(20);//消抖
		if(KEY1==0)
		{
			while(KEY1 == 0);//等待按键松开
			mode++;
			if(mode>2)mode=0;
			if(mode==0)//日间模式
			{
				OLED_ShowCHinese(0+16*0,0,9);
				OLED_ShowCHinese(0+16*1,0,10);
				OLED_ShowCHinese(0+16*2,0,11);
				OLED_ShowCHinese(0+16*3,0,12);//显示“日间模式”
				OLED_ShowString(2,1,"Lux:  %");
				OLED_ShowString(3,1,"Temp: ");
				OLED_ShowString(2,10,"FAN:ON ");
				OLED_ShowString(3,10,"UV:OFF");
				OLED_ShowString(4,10,"PTC:OFF");
				FAN=1;
				PTC=0;
				UV=0;
				displayTemperature();  //显示温度
				displayLight();   //显示光照
			}
			else if(mode==1)//夜间模式
			{
				OLED_ShowCHinese(0+16*0,0,7);
				OLED_ShowCHinese(0+16*1,0,8);
				OLED_ShowCHinese(0+16*2,0,11);
				OLED_ShowCHinese(0+16*3,0,12);//显示“夜间模式”
				OLED_ShowString(2,1,"Lux:  %");
				OLED_ShowString(3,1,"Temp: ");
				OLED_ShowString(2,10,"FAN:ON ");
				OLED_ShowString(3,10,"UV:ON ");
				OLED_ShowString(4,10,"PTC:ON ");
				FAN=1;
				PTC=1;
				UV=1;
				displayTemperature();  //显示温度
				displayLight();   //显示光照
			} 
		}
	}
	//按键控制风扇
	if(KEY2 == 0)
	{
		delay_ms(20);//消抖	
		if(KEY2 == 0)
		{
			while(KEY2 == 0);
			if(FAN==1)//当前是开启状态
			{
				OLED_ShowString(2,10,"FAN:OFF");
				FAN=0;
			}
			else
			{
				OLED_ShowString(2,10,"FAN:ON ");
				FAN=1;
			}
		}
	}
	//按键控制PTC
	if(KEY3==0)
	{
		delay_ms(20);
		if(KEY3==0)
		{
			while(KEY3==0);//等待释放
			if(PTC==1)//当前是开启状态
			{
				OLED_ShowString(4,10,"PTC:OFF");
				PTC=0;
			}
			else
			{
				OLED_ShowString(4,10,"PTC:ON ");
				PTC=1;
			}
		}
	}
	//按键控制UV
	if(KEY4==0)
	{
		delay_ms(20);
		if(KEY4==0)
		{
			while(KEY4==0);//等待释放
			if(UV==1)//当前时开启状态
			{
				OLED_ShowString(3,10,"UV:OFF");
				UV=0;
			}
			else
			{
				OLED_ShowString(3,10,"UV:ON ");
				UV=1;
			}
		}
	}
}

int main(void)
{
	delay_init();	    //延时函数初始化	  
	TIM3_Init(4999,719);   //定时器初始化，定时1ms
	DS18B20_GPIO_Init();
	DS18B20_Init();
	ReadTemperature();
	Adc_Init();          //ADC初始化
	GPIO_Init_ALL();    //按键初始化
	uart1_Init(9600);
	OLED_Init();          //初始化OLED
	OLED_Clear();         // 清屏
	// 显示"家用智能灭蚊器"
	OLED_ShowCHinese(0+16*0,0,0);
	OLED_ShowCHinese(0+16*1,0,1);
	OLED_ShowCHinese(0+16*2,0,2);
	OLED_ShowCHinese(0+16*3,0,3);
	OLED_ShowCHinese(0+16*4,0,4);
	OLED_ShowCHinese(0+16*5,0,5);
	OLED_ShowCHinese(0+16*6,0,6);
	delay_ms(1000);
	OLED_Clear();  
	OLED_ShowCHinese(0+16*0,0,9);
	OLED_ShowCHinese(0+16*1,0,10);
	OLED_ShowCHinese(0+16*2,0,11);
	OLED_ShowCHinese(0+16*3,0,12);//显示“日间模式”
	OLED_ShowString(2,1,"Lux:  %");
	OLED_ShowString(3,1,"Temp: ");
	OLED_ShowString(2,10,"FAN:ON ");
	OLED_ShowString(3,10,"UV:OFF");
	OLED_ShowString(4,10,"PTC:OFF");
	FAN=1;
	PTC=0;
	UV=0;
	while(1)
	{  
		keyscan();
		displayTemperature();  //显示温度
		displayLight();   //显示光照
		if(mode==2)
		{
			OLED_ShowCHinese(0+16*0,0,13);
			OLED_ShowCHinese(0+16*1,0,14);
			OLED_ShowCHinese(0+16*2,0,11);
			OLED_ShowCHinese(0+16*3,0,12);//显示“自动模式”
			displayTemperature();  //显示温度
			displayLight();   //显示光照
			if(light < setLightValue)  // 光线暗
			{
				OLED_ShowString(2,1,"Lux:  %");
				OLED_ShowString(3,1,"Temp: ");
				OLED_ShowString(2,10,"FAN:ON ");
				OLED_ShowString(3,10,"UV:ON ");
				OLED_ShowString(4,10,"PTC:ON ");
				FAN = 1;   // 风扇开
				UV = 1;    // 紫外灯开
				PTC = 1;   // PTC开
			}
			else
			{
				OLED_ShowString(2,1,"Lux:  %");
				OLED_ShowString(3,1,"Temp: ");
				OLED_ShowString(2,10,"FAN:ON ");
				OLED_ShowString(3,10,"UV:OFF");
				OLED_ShowString(4,10,"PTC:OFF");
				FAN = 1;   // 风扇开
				UV = 0;    // 紫外灯关
				PTC =0 ;   // PTC关
			}
		}
		//蓝牙通讯
		if (usart1_rx_complete)
		{
			// 风扇控制
			if (strcmp(Usart1RecBuf, "FAN_ON") == 0)
			{
				FAN = 1;  // 风扇开
				OLED_ShowString(2,10,"FAN:ON ");
				uart1_SendStr("FAN_ON OK\r\n");
			}
			else if (strcmp(Usart1RecBuf,"FAN_OFF") == 0)
			{
				FAN = 0;  // 风扇关
				OLED_ShowString(2,10,"FAN:OFF");
				uart1_SendStr("FAN_OFF OK\r\n");
			}
			// 紫外灯控制
			else if (strcmp(Usart1RecBuf,"UV_ON") == 0)
			{
				UV = 1;   // 紫外灯开
				OLED_ShowString(3,10,"UV:ON ");
				uart1_SendStr("UV_ON OK\r\n");
			}
			else if (strcmp(Usart1RecBuf,"UV_OFF") == 0)
			{
				UV = 0;   // 紫外灯关
				OLED_ShowString(3,10,"UV:OFF");
				uart1_SendStr("UV_OFF OK\r\n");
			}
			// PTC加热控制
			else if (strcmp(Usart1RecBuf,"PTC_ON") == 0)
			{
				PTC = 1;  // PTC开
				OLED_ShowString(4,10,"PTC:ON ");
				uart1_SendStr("PTC_ON OK\r\n");
			}
			else if (strcmp(Usart1RecBuf,"PTC_OFF") == 0)
			{
				PTC = 0;  // PTC关
				OLED_ShowString(4,10,"PTC:OFF");
				uart1_SendStr("PTC_OFF OK\r\n");
			}
			else if (strcmp(Usart1RecBuf, "STATUS") == 0)
			{
				char status_str[64]; // 创建一个字符串缓冲区
				// 把数据格式化到这个字符串里
				sprintf(status_str, "TEMP:%d , LIGHT:%d\r\n", temperature, light);
				// 通过蓝牙发送出去
				uart1_SendStr(status_str);
			}
			// 清空标志和缓冲区
			usart1_rx_complete = 0;
			RxCounter = 0;
			memset(Usart1RecBuf, 0, USART1_RXBUFF_SIZE);
		}
		delay_ms(20);
	}
}

void TIM3_IRQHandler(void)   //TIM3中断,50毫秒一次中断
{
	static u16 timeCount1 = 0;
	static u16 timeCount2 = 0;
	if(TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) //检查指定的TIM中断发生与否:TIM 中断源 
	{
		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  //清除TIMx的中断待处理位:TIM 中断源 
		timeCount1++;
		timeCount2++;
		if(timeCount1 >= 30)  //300ms
		{
			timeCount1 = 0;
			shanshuo = !shanshuo;
			shuaxin = 1;
		}
		
	}
}

