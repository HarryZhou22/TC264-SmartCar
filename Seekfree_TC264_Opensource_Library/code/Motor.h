/*
 * Motor.h
 *
 *  Created on: 2026年12月2日
 *      Author: HarryZhou
 */
#ifndef CODE_MOTOR_H_
#define CODE_MOTOR_H_

#include "zf_common_headfile.h"

#define MotorL_pwm ATOM0_CH0_P21_2   //pwm1  就是int age
#define MotorL_turn P21_6  //1DIR   轮子往前or往后转 这里是在gpio里面找的

#define MotorR_pwm ATOM0_CH1_P21_3   //这里是右电机 2pwm和2DIR
#define MotorR_turn P20_3

void Motor_Init(void);
void MotorL_SetSpeed(int pwm);//左电机函数声明
void MotorR_SetSpeed(int pwm);//右电机函数声明



#endif
