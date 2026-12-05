#include "Servo.h"

uint16 pwm = SERVO_PWMMID;
uint16 real = SERVO_PWMMID;

void Servo_Init(void)
{
    pwm_init(ATOM1_CH1_P33_9, 50, SERVO_PWMMID);
}

void Servo_Ctrl(uint16 pwm)
{


    if (SERVO_PWMMAX < pwm)  //限制舵机转动角度
    {
            real = SERVO_PWMMAX;
        }
        else if (SERVO_PWMMIN > pwm)
        {
            real = SERVO_PWMMIN;
        }
        else
        {
            real = pwm;
        }

        pwm_set_duty(ATOM1_CH1_P33_9, real);
    }
