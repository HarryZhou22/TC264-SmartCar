#include "Image.h"
#define GRAY_LEVELS 256  // uint8 灰度范围是 0～255，共 256 种亮度

uint8 base_image[MT9V03X_H][MT9V03X_W]; //留给自己处理的原始灰度图
uint8 image[MT9V03X_H][MT9V03X_W];  //摄像头获取的
uint8 img_threshold = 127;  // 第一帧尚未算出有效阈值时的初值

/*****************************根据 base_image 计算本帧阈值******************************************/
// static 表示这个函数只在 Image.c 内部使用，主函数只需调用 Image_Binarize()。
static uint8 Image_OtsuThreshold(void)
{
    uint16 pixelCount[GRAY_LEVELS] = {0}; // 直方图，每次处理新帧都从零开始
    uint32 sample_count = 0;              // 实际抽取的像素个数
    uint32 gray_sum = 0;                  // 全部抽样像素的灰度总和
    uint32 dark_count = 0;                // 暗组像素个数
    uint32 dark_sum = 0;                  // 暗组像素的灰度总和
    uint16 row, col, t;
    float best_score = -1.0f;
    uint8 best_threshold = img_threshold; // 单一灰度、分不出两组时沿用上次阈值

    // 第一步：沿用学长的隔点抽样。每隔一行、每隔一列取一个像素。
    // 当前 120 × 188 的图，一共抽取 60 × 94 = 5640 个点。
    for (row = 0; row < MT9V03X_H; row += 2)
    {
        for (col = 0; col < MT9V03X_W; col += 2)
        {
            uint8 gray = base_image[row][col];

            pixelCount[gray]++;  // 下标 gray 是亮度，数组里存的是出现次数
            gray_sum += gray;
            sample_count++;
        }
    }
    // 第二步：依次尝试分界值 t。
    // 灰度 <= t 归入暗组；灰度 > t 归入亮组。
    for (t = 0; t < GRAY_LEVELS - 1; t++)
    {
        uint32 bright_count;
        float dark_mean, bright_mean, difference, score;
        // t 每增加一级，只需要把“灰度恰好等于 t”的像素加入暗组。
        dark_count += pixelCount[t];
        dark_sum += (uint32)t * pixelCount[t];
        bright_count = sample_count - dark_count;
        if (dark_count == 0)
            continue;  // 暗组还没有像素，暂时算不出暗组平均亮度

        if (bright_count == 0)
            break;     // 亮组已经空了，再提高 t 也不会出现新的有效分组
        dark_mean   = (float)dark_sum / dark_count;
        bright_mean = (float)(gray_sum - dark_sum) / bright_count;
        difference  = bright_mean - dark_mean;
        // 大津法评分。两组平均亮度相差越大，且各自都有足够像素，分数越高。
        // 同一帧的抽样总数固定，用两组“个数”代替“占比”不会改变最佳阈值。
        score = (float)dark_count * bright_count * difference * difference;

        if (score > best_score)
        {
            best_score = score;
            best_threshold = (uint8)t;
        }
    }

    return best_threshold;
}
// 对外接口：先算一个阈值，再用它处理整张图。
void Image_Binarize(void)
{
    uint16 row, col;
    img_threshold = Image_OtsuThreshold();

    // 这里 row++、col++，因为黑白图上的每个像素都要写。
    for (row = 0; row < MT9V03X_H; row++)
    {
        for (col = 0; col < MT9V03X_W; col++)
        {
            if (base_image[row][col] > img_threshold)
                image[row][col] = 255;   // 亮于阈值，记为白色
            else
                image[row][col] = 0;     // 其余记为黑色
        }
    }
}



/***************************寻找左右边线和中线****************************************/
int left_boundary  = -1;
int right_boundary = -1;
int middle         = -1;
uint8 Image_FindBoundaries(void)
{
    // static 让这个值能跨帧保留。第一帧先从画面中心附近找。
    static int last_middle = MT9V03X_W / 2;
    int col;
    int seed = -1;
    int distance;
    int best_distance = MT9V03X_W;
    int left, right;
    // 先清掉上一帧的输出。last_middle 单独保存上次成功的位置。
    left_boundary  = -1;
    right_boundary = -1;
    middle         = -1;
    // 第一步：找离上次中点最近、且左右相邻像素也是白色的点。
    // 从 1 扫到 W-2，保证 col-1 和 col+1 都在图像范围内。
    for (col = 1; col < MT9V03X_W - 1; col++)
    {
        if (image[SCAN_ROW][col - 1] == 255 &&
            image[SCAN_ROW][col]     == 255 &&
            image[SCAN_ROW][col + 1] == 255)
        {
            distance = col - last_middle;
            if (distance < 0)
                distance = -distance;
            if (distance < best_distance)
            {
                best_distance = distance;
                seed = col;
            }
        }
    }
    if (seed < 0)
        return 0;  // 这一行连三个连续白点都没找到
    // 第二步：从同一个 seed 向两边走，找到这段连续白色区域的两端。
    left = seed;
    while (left > 0 && image[SCAN_ROW][left - 1] == 255)
        left--;
    right = seed;
    while (right < MT9V03X_W - 1 && image[SCAN_ROW][right + 1] == 255)
        right++;
    // 这版只接受两侧都看到了黑白交界的结果。
    // 白色一直延伸到画面边缘时，那一侧的真实边界可能在画面外。
    if (left == 0 || right == MT9V03X_W - 1)
        return 0;
    // 第三步：保存本帧的三个点，并记住中点供下一帧找 seed。
    left_boundary  = left;
    right_boundary = right;
    middle         = (left + right) / 2;
    last_middle    = middle;
    return 1;
}




/*************************基点拓展成边线***********************************/
// 每一行各保存一个左边界、右边界和中点。
int left_line[MT9V03X_H];
int right_line[MT9V03X_H];
int mid_line[MT9V03X_H];
// 沿用视频的局部搜索范围，包含起点在内：向赛道内看 10 个位置，
// 向赛道外看 5 个位置。内外两次搜索共用同一个起点。
#define SEARCH_IN_COUNT   10
#define SEARCH_OUT_COUNT   5
// 判断 (row, col) 是否是指定一侧的边界。
// inside_step = +1 查左边界，inside_step = -1 查右边界。
static uint8 Image_IsBoundary(int row, int col, int inside_step)
{
    // 后面会读 col 左右各一格，先检查范围。
    if (col < 1 || col >= MT9V03X_W - 1)
        return 0;
    return image[row][col - inside_step] == 0   &&  // 外面是黑色
           image[row][col]               == 255 &&  // 边界点是白色
           image[row][col + inside_step] == 255;    // 里面也是白色
}
// 在当前行找一侧边界，找到返回列号，找不到返回 -1。
static int Image_FindEdge(int row, int last_col, int inside_step, int center)
{
    int offset;
    int col;
    // 1. 先从上一次边界位置往赛道内部搜索。
    for (offset = 0; offset < SEARCH_IN_COUNT; offset++)
    {
        col = last_col + offset * inside_step;
        if (Image_IsBoundary(row, col, inside_step))
            return col;
    }
    // 2. 再向赛道外部搜索。起点已经检查过，从相邻位置开始。
    for (offset = 1; offset < SEARCH_OUT_COUNT; offset++)
    {
        col = last_col - offset * inside_step;
        if (Image_IsBoundary(row, col, inside_step))
            return col;
    }
    // 3. 局部没找到，从上一次有效的赛道中点向这一侧重新搜索。
    // 查左边界时 col 递减；查右边界时 col 递增。
    for (col = center; col >= 1 && col < MT9V03X_W - 1; col -= inside_step)
    {
        if (Image_IsBoundary(row, col, inside_step))
            return col;
    }

    return -1;
}
void Image_FindLines(void)
{
    int row;
    int left, right;
    int last_left, last_right;
    int center;

    // 每帧先清空，避免把上一帧找到的位置画到这一帧。
    for (row = 0; row < MT9V03X_H; row++)
    {
        left_line[row]  = -1;
        right_line[row] = -1;
        mid_line[row]   = -1;
    }

    // 调用你已有的函数，得到底部扫描行的两个基点。
    if (Image_FindBoundaries() == 0)
        return;

    left_line[SCAN_ROW]  = left_boundary;
    right_line[SCAN_ROW] = right_boundary;
    mid_line[SCAN_ROW]   = middle;

    last_left  = left_boundary;
    last_right = right_boundary;
    center     = middle;

    // 底部一行已经有结果，所以从它上面那一行开始。
    // row 用 int，向上搜时可以正常递减。
    for (row = SCAN_ROW - 1; row > SEARCH_END_ROW; row--)
    {
        left  = Image_FindEdge(row, last_left,  +1, center);
        right = Image_FindEdge(row, last_right, -1, center);

        // 两边都找到了，但顺序颠倒，说明这对边界不可靠。
        if (left >= 0 && right >= 0 && left >= right)
            continue;

        // 哪侧找到就记录哪侧。漏掉一行时，下一行仍可尝试找回。
        if (left >= 0)
        {
            left_line[row] = left;
            last_left = left;
        }

        if (right >= 0)
        {
            right_line[row] = right;
            last_right = right;
        }

        // 同一行两侧都有效，才计算该行中点。
        if (left >= 0 && right >= 0)
        {
            center = (left + right) / 2;
            mid_line[row] = center;
        }
    }
}


/*******************中线权重****************************/
// 每个数对应原图的一行。权重越大，该行红点对最终中线的影响越大。
// 这张表对应当前 188 × 120 摄像头图像，数组下标是行号 0～119。
static const uint8 mid_weight[MT9V03X_H] =
{
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  //   0～9
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  //  10～19
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  //  20～29
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  //  30～39
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  //  40～49
     6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  //  50～59
     7,  8,  9, 10, 11, 12, 13, 14, 15, 16,  //  60～69
    17, 18, 19, 20, 20, 20, 20, 19, 18, 17,  //  70～79
    16, 15, 14, 13, 12, 11, 10,  9,  8,  7,  //  80～89
     6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  //  90～99
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  // 100～109
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1   // 110～119
};

int final_mid_line = -1;

void Image_UpdateWeightedMiddle(void)
{
    int row;
    int current_middle;
    int weighted_sum = 0;  // 累加：有效中点列号 × 该行权重
    int weight_sum = 0;    // 只累加有效行的权重

    // 和你已有的搜线范围一致：当前从第 119 行到第 31 行
    for (row = SCAN_ROW; row > SEARCH_END_ROW; row--)
    {
        int col = mid_line[row];

        if (col < 0 || col >= MT9V03X_W)
            continue;

        weighted_sum += col * mid_weight[row];
        weight_sum   += mid_weight[row];
    }

    // 整帧没有有效红点，标记丢线，同时避免除以 0
    if (weight_sum == 0)
    {
        final_mid_line = -1;
        return;
    }

    // 先算这一帧的加权平均列号。加半个分母，让整数除法四舍五入。
    current_middle = (weighted_sum + weight_sum / 2) / weight_sum;

    if (final_mid_line < 0)
    {
        // 第一帧，或丢线后重新找到赛道：直接采用本帧结果
        final_mid_line = current_middle;
    }
    else
    {
        // 等号右边的 final_mid_line 仍是上一次的结果。
        // 上一次占 1/5，本次占 4/5；加 2 是为了除以 5 时四舍五入。
        final_mid_line = (final_mid_line + 4 * current_middle + 2) / 5;
    }
}
