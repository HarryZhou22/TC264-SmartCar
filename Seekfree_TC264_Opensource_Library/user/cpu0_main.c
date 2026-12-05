/*********************************************************************************************************************
* TC264 Opensourec Library 即（TC264 开源库）是一个基于官方 SDK 接口的第三方开源库
* Copyright (c) 2022 SEEKFREE 逐飞科技
*
* 本文件是 TC264 开源库的一部分
*
* TC264 开源库 是免费软件
* 您可以根据自由软件基金会发布的 GPL（GNU General Public License，即 GNU通用公共许可证）的条款
* 即 GPL 的第3版（即 GPL3.0）或（您选择的）任何后来的版本，重新发布和/或修改它
*
* 本开源库的发布是希望它能发挥作用，但并未对其作任何的保证
* 甚至没有隐含的适销性或适合特定用途的保证
* 更多细节请参见 GPL
*
* 您应该在收到本开源库的同时收到一份 GPL 的副本
* 如果没有，请参阅<https://www.gnu.org/licenses/>
*
* 额外注明：
* 本开源库使用 GPL3.0 开源许可证协议 以上许可申明为译文版本
* 许可申明英文版在 libraries/doc 文件夹下的 GPL3_permission_statement.txt 文件中
* 许可证副本在 libraries 文件夹下 即该文件夹下的 LICENSE 文件
* 欢迎各位使用并传播本程序 但修改内容时必须保留逐飞科技的版权声明（即本声明）
*
* 文件名称          cpu0_main
* 公司名称          成都逐飞科技有限公司
* 版本信息          查看 libraries/doc 文件夹内 version 文件 版本说明
* 开发环境          ADS v1.10.2
* 适用平台          TC264D
* 店铺链接          https://seekfree.taobao.com/
*
* 修改记录
* 日期              作者                备注
* 2022-09-15       pudding            first version
********************************************************************************************************************/
#include "zf_common_headfile.h"
#pragma section all "cpu0_dsram"

#include "Image.h"
#include "Control.h"
#include <string.h>
static seekfree_assistant_camera_struct camera_info;    //逐飞助手
// 把一条线从“每行的列号”转换成逐飞助手需要的 (x, y) 坐标，再发送
static void SendLineToPC(const int line[], uint16 color)
{
    static seekfree_assistant_camera_boundary_uint8_struct points[MT9V03X_H];
    seekfree_assistant_camera_boundary_struct line_info;
    uint16 count = 0;
    int row;

    for (row = SCAN_ROW; row > SEARCH_END_ROW; row--)
    {
        int col = line[row];

        // -1 表示这一行没找到线，跳过无效点
        if (col < 0 || col >= MT9V03X_W)
            continue;

        points[count].x = (uint8)col;  // x 是原图列号
        points[count].y = (uint8)row;  // y 是原图行号
        count++;
    }

    if (count > 0)
    {
        seekfree_assistant_camera_boundary_config(
            &line_info, SEEKFREE_ASSISTANT_DATA_TYPE_UINT8,
            color, count, points);

        seekfree_assistant_camera_boundary_send(&line_info);
    }
}



int core0_main(void)
{

    clock_init();
    debug_init();
    seekfree_assistant_interface_init(SEEKFREE_ASSISTANT_DEBUG_UART);
    seekfree_assistant_camera_config(&camera_info,
                                     SEEKFREE_ASSISTANT_CAMERA_TYPE_MT9V03X,
                                     MT9V03X_W, MT9V03X_H, image[0]);    //也是逐飞助手
    Motor_Init();   //电驱初始化
    Servo_Init();    //舵机初始化
    ips114_init();  //1.14寸屏幕初始化
    mt9v03x_init();  //摄像头初始化，mt9v03x_image[MT9V03X_H][MT9V03X_W];图像数据存储数组
    pit_init(CCU60_CH0,1000); //多用定时器中断，在zf_driver_pit.c里面，  500um的周期
    pit_init(CCU60_CH1,1000);


    cpu_wait_event_ready();
    while (TRUE)
    {
        MotorL_SetSpeed(0);          //设置左右电机速度，学长说不是设置了电机速度左右就跑一样快 还需要PID
        MotorR_SetSpeed(0);

        ips114_show_string(0,16,"pwm");     //显示器显示
        ips114_show_int(32,16,real,4);   //显示器显示

        Servo_Ctrl(pwm);

        if (mt9v03x_finish_flag)    //显示器上看灰度图+大津法
        {
           int row;

            // 1.摄像头刚采完一帧，把它复制到自己的灰度图数组
            memcpy(base_image[0], mt9v03x_image[0], sizeof(base_image));  //base_iamge是自己定义的
            mt9v03x_finish_flag = 0;
            // 2. 根据这一帧计算 img_threshold，并生成黑白图 image。
            Image_Binarize();                         // 灰度图 → 黑白图 image
            // 3. 找到底行左右基点，再从下往上逐行找左边、右边和中点
            Image_FindLines();
            Image_UpdateWeightedMiddle();  // 新增：把本帧的多个红点算成一个列号
            Control_Steer(final_mid_line);     // 新增：用本帧结果控制前轮
            SendLineToPC(left_line,  RGB565_GREEN);           // 左边线
            SendLineToPC(right_line, RGB565_BLUE);            // 右边线
            SendLineToPC(mid_line,   RGB565_RED);             // 中线
            seekfree_assistant_camera_send(&camera_info);     // 最后发底图，每帧只发一次

            // 摄像头原图仍是 188 × 120，显示时放大到整块 IPS114
            enum { DISPLAY_W = 240, DISPLAY_H = 135 };

            ips114_show_gray_image(0, 0, image[0],
                                   MT9V03X_W, MT9V03X_H,  // 摄像头原图宽、高
                                   DISPLAY_W, DISPLAY_H,  // 屏幕上显示的宽、高
                                   0);

            ips114_show_string(0, 0, "MID");
            ips114_show_int(32, 0, final_mid_line, 3);
            ips114_show_string(80, 0, "PWM");
            ips114_show_int(112, 0, real, 3);

            // 没有找到底部基点时，本帧只显示黑白图
            if (left_boundary < 0 || right_boundary < 0)
                continue;

            // 屏幕上的每一行，都对应原图里的一行
            for (int y = 0; y < DISPLAY_H; y++)
            {
                row = y * MT9V03X_H / DISPLAY_H;

                if (row > SCAN_ROW || row <= SEARCH_END_ROW)
                    continue;

                // 把原图的列号换成屏幕的横坐标，使彩线贴在放大后的图上
                if (left_line[row] >= 0 && left_line[row] < MT9V03X_W)
                {
                    uint16 x = (uint16)((left_line[row] * DISPLAY_W + MT9V03X_W - 1) / MT9V03X_W);
                    ips114_draw_point(x, (uint16)y, RGB565_GREEN);
                }

                if (right_line[row] >= 0 && right_line[row] < MT9V03X_W)
                {
                    uint16 x = (uint16)((right_line[row] * DISPLAY_W + MT9V03X_W - 1) / MT9V03X_W);
                    ips114_draw_point(x, (uint16)y, RGB565_BLUE);
                }

                if (mid_line[row] >= 0 && mid_line[row] < MT9V03X_W)
                {
                    uint16 x = (uint16)((mid_line[row] * DISPLAY_W + MT9V03X_W - 1) / MT9V03X_W);
                    ips114_draw_point(x, (uint16)y, RGB565_RED);
                }
            }
        }
    }
}

#pragma section all restore
