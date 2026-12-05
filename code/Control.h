#ifndef CODE_CONTROL_H_
#define CODE_CONTROL_H_

#include "zf_common_headfile.h"

// mid_col 是本帧的加权中线列号，-1 表示丢线，所以参数用 int。
void Control_Steer(int mid_col);


#endif
