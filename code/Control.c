#include "Control.h"
#include "Servo.h"
#include "Image.h"

// 188 列图像的中间在第 93、94 列之间，先取 93。
// 以后把车摆在直道正中，可用实测的稳定中线列号替换它。
#define STEER_CENTER_COL    ((MT9V03X_W - 1) / 2)

// 初次架车测试：中线每偏 1 个像素，PWM 改变 1 个单位。
#define STEER_PIXELS_PER_PWM    2

// 暂按“PWM 增大时前轮右转”编写。实车方向相反就改成 (-1)。
#define STEER_DIRECTION         1

void Control_Steer(int mid_col)
{
    int target_pwm = SERVO_PWMMID;

    if (mid_col >= 0 && mid_col < MT9V03X_W)
    {
        // 中线在画面右侧，error 为正；在左侧，error 为负。
        int error = mid_col - STEER_CENTER_COL;
        target_pwm += STEER_DIRECTION * error / STEER_PIXELS_PER_PWM;
    }
    // 本帧丢线时，target_pwm 保持为中值，前轮回正。

    // 先按有符号数限幅，再转成 Servo_Ctrl() 接受的 uint16。
    if (target_pwm < SERVO_PWMMIN)
        target_pwm = SERVO_PWMMIN;
    else if (target_pwm > SERVO_PWMMAX)
        target_pwm = SERVO_PWMMAX;

    pwm = (uint16)target_pwm;  // 复用你已有的全局变量，方便观察目标值
    Servo_Ctrl(pwm);
}
