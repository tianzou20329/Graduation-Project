#ifndef __GPIO_H
#define __GPIO_H	 
#include "sys.h"
//////////////////////////////////////////////////////////////////////////////////	 

#define FAN PAout(0)
#define PTC PAout(3)
#define UV PAout(4)

#define KEY1 PBin(12)
#define KEY2 PBin(13)
#define KEY3 PBin(14)
#define KEY4 PBin(15)

void GPIO_Init_ALL(void);//≥ı ºªØ
	 				    
#endif

