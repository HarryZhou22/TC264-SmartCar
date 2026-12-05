/*
 * Motor.c
 *
 *  Created on: 2026年12月2日
 *      Author: HarryZhou
 */
#include "Motor.h"


void Motor_Init(void)
{
    gpio_init(MotorL_turn,GPO,1,GPO_PUSH_PULL); //0和1 是正转和反转 推挽输出
    pwm_init(MotorL_pwm,5000,0);
    gpio_init(MotorR_turn,GPO,1,GPO_PUSH_PULL); //0和1 是正转和反转 推挽输出
    pwm_init(MotorR_pwm,5000,0);
}

void MotorL_SetSpeed(int pwm) //设置左电机速度函数
{
    if(pwm>=0)
    {
        gpio_set_level(MotorL_turn, 0);
        pwm_set_duty(MotorL_pwm,pwm);
    }
    else
    {
        gpio_set_level(MotorL_turn, 1);
        pwm_set_duty(MotorL_pwm,-pwm);
    }
}
void MotorR_SetSpeed(int pwm) //设置左电机速度函数
{
    if(pwm>=0)
    {
        gpio_set_level(MotorR_turn, 0);
        pwm_set_duty(MotorR_pwm,pwm);
    }
    else
    {
        gpio_set_level(MotorR_turn, 1);
        pwm_set_duty(MotorR_pwm,-pwm);
    }
}

