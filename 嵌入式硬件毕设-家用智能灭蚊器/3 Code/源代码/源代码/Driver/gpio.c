#include "gpio.h"

void GPIO_Init_ALL(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 1. 使能GPIOA、GPIOB、GPIOC时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOC, ENABLE);
    
    // 2. 初始化按键引脚（PB12-PB15，上拉输入）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 上拉输入
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    // 3. 初始化输出引脚（PA0、PA3、PA4，推挽输出）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_3 | GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 4. 设置初始状态
    // 继电器低电平触发：初始设置为高电平（关闭）
    // MOS管高电平导通：初始设置为低电平（关闭）
    GPIO_SetBits(GPIOA, GPIO_Pin_0);   // FAN = 1（继电器释放，风扇停）
    GPIO_SetBits(GPIOA, GPIO_Pin_3);   // PTC = 1（继电器释放，PTC停）
    GPIO_ResetBits(GPIOA, GPIO_Pin_4); // UV = 0（MOS管关闭，紫外灯灭）
}