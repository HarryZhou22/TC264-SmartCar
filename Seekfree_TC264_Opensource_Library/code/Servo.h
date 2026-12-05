#ifndef CODE_SERVO_H_
#define CODE_SERVO_H_

#include "zf_common_headfile.h"

#define SERVO_PWMMID 750    //自己定义的（找到的）舵机中值
#define SERVO_PWMMAX 800    //舵机最大值
#define SERVO_PWMMIN 700    //舵机最小值

extern uint16 pwm;  //定义全局变量
extern uint16 real; //定义pwm真实值

void Servo_Init(void);
void Servo_Ctrl(uint16 pwm);

#endif
