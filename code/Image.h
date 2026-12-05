#ifndef CODE_IMAGE_H_
#define CODE_IMAGE_H_

#include "zf_common_headfile.h"

// 数组按 [行][列] 排列。当前工程是 120 行、188 列。
extern uint8 base_image[MT9V03X_H][MT9V03X_W];  // 原始图像全局变量，重要
extern uint8 image[MT9V03X_H][MT9V03X_W];       // 二值图：黑色 0，白色 255
extern uint8 img_threshold;                     // 本帧使用的灰度阈值
// 调用前先把一帧灰度图复制到 base_image；调用后从 image 读取黑白图。
void Image_Binarize(void);

// 搜索左右边界的行。图像有 120 行时，最后一行的下标是 119。
#define SCAN_ROW  (MT9V03X_H - 1)
// 保存本帧的左右边界列号。-1 表示这一侧没有找到可见的黑白交界。
extern int left_boundary;
extern int right_boundary;
extern int middle;            // 两个边界的中点列号，取整数方便画点
// 返回 1：本帧找到一对完整边界；返回 0：本帧结果无效。
uint8 Image_FindBoundaries(void);

// 从 SCAN_ROW 向上搜，循环条件为 row > SEARCH_END_ROW。
#define SEARCH_END_ROW  30
// 下标是图像行号，数组里保存列号。-1 表示本帧该行没有有效结果。
extern int left_line[MT9V03X_H];
extern int right_line[MT9V03X_H];
extern int mid_line[MT9V03X_H];
// 输入是 Image_Binarize() 生成的全局二值图 image。
// 函数内部先找底部基点，再向上逐行搜索。
void Image_FindLines(void);

/***************************///中线权重
// 本帧加权、平滑后的中线列号：0～187；-1 表示本帧没有有效中点
extern int final_mid_line;
// 在 Image_FindLines() 之后，每帧调用一次，更新 final_mid_line
void Image_UpdateWeightedMiddle(void);

#endif
