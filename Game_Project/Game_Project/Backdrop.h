#pragma once
// 场景共用背景：红月红魔馆那张图 + 一点视差晃动 + 一条从上到下的连续压暗曲线。
//
// 为什么抽成一个结构体：主菜单和选关界面要的是"同一个背景"，如果两边各写
// 一份，改图/改遮罩就得改两处，迟早不一致。抽出来后两边各自只持有一个
// Backdrop 成员，Update / Draw 各一行。
//
// 关键设计：背景按 1.10 倍过扫描（画得比窗口大 10%），多出来的部分就是
// 晃动的余量——不过扫描的话一晃就露出图边。

#include <raylib.h>

#include "Assets.h"
#include "Sway.h"

struct Backdrop
{
    Sway  sway;                 // 视差状态（鼠标速度驱动，带惯性）
    float overscan = 1.10f;     // 过扫描倍数：1.10 = 四周各多留 5%

    // 把背景定格在指定偏移，用于调试/截图。最终版没有调用点。
    //
    // 参数：
    //   x —— 水平位移（像素）。
    //   y —— 垂直位移（像素）。
    void Freeze(float x, float y) { sway.Freeze(x, y); }

    // 每帧调用一次，推进视差物理。
    //
    // 参数：
    //   dt —— 上一帧耗时（秒）。
    // 内部流程：
    //   1. 取背景图尺寸，按"窗口 / 图"算 cover 比例，再乘过扫描倍数；
    //   2. 用"画出来的尺寸 - 窗口尺寸"的一半作为可移动余量（左右各一半）；
    //   3. 把余量交给 sway.Update，鼠标速度大就偏得多，停下就回正。
    // 注意：这里取纹理走的是缓存，每帧调用不会重复读盘。
    void Update(float dt)
    {
        const Texture2D tex = Assets::Get().Tex("menu_bg.png");
        const float W = (float)GetScreenWidth();
        const float H = (float)GetScreenHeight();

        float marginX = 0.0f;
        float marginY = 0.0f;
        if (tex.id != 0)
        {
            // cover 比例：取两个方向里更大的那个，保证铺满且不变形
            const float sc = ((W / (float)tex.width) > (H / (float)tex.height))
                                 ? (W / (float)tex.width) : (H / (float)tex.height);
            marginX = (tex.width  * sc * overscan - W) * 0.5f;
            marginY = (tex.height * sc * overscan - H) * 0.5f;
        }

        sway.Update(dt, GetMousePosition(), marginX, marginY);
    }

    // 画背景 + 压暗。无参数；每帧调一次，放在场景 Draw 的最前面。
    //
    // 画序：先铺背景（带 sway 偏移），再叠遮罩。
    // 纹理缺失时会退回纯深色底，避免出现洋红占位图挡在标题后面。
    void Draw() const
    {
        const Texture2D tex = Assets::Get().Tex("menu_bg.png");
        const float W = (float)GetScreenWidth();
        const float H = (float)GetScreenHeight();

        if (tex.id != 0)
        {
            const float sc = ((W / (float)tex.width) > (H / (float)tex.height))
                                 ? (W / (float)tex.width) : (H / (float)tex.height);
            const float drawW = tex.width  * sc * overscan;
            const float drawH = tex.height * sc * overscan;

            // 居中放置后再叠加 sway 偏移；偏移量被 Sway 夹在余量内，所以不会露边
            DrawTexturePro(tex, Rectangle{ 0, 0, (float)tex.width, (float)tex.height },
                           Rectangle{ (W - drawW) * 0.5f + sway.x,
                                      (H - drawH) * 0.5f + sway.y, drawW, drawH },
                           Vector2{ 0, 0 }, 0.0f, WHITE);
        }
        else
        {
            DrawRectangle(0, 0, (int)W, (int)H, Color{ 18, 10, 14, 255 });
        }

        DrawScrim(W, H);
    }

    // 从上到下画一条连续的压暗曲线。静态函数，不依赖实例状态。
    //
    // 参数：
    //   W —— 窗口宽度（像素）。
    //   H —— 窗口高度（像素）。
    //
    // 为什么分成四段而不是一次画完：raylib 的渐变只有两端两个颜色，
    // 想要"上深 -> 中浅 -> 下深"必须分段。关键是**相邻两段共享端点值**
    // （前一段的终点 alpha 等于后一段的起点 alpha），这样拼缝处差值为 0，
    // 肉眼看不到横线。之前各段独立取值结果是屏幕上两条明显色带。
    static void DrawScrim(float W, float H)
    {
        struct Seg { float y0, y1, a0, a1; };   // 起止高度比例 + 起止 alpha
        const Seg segs[] = {
            { 0.00f, 0.13f, 0.62f, 0.08f },     // 顶部压暗，往下渐浅
            { 0.13f, 0.40f, 0.08f, 0.16f },     // 标题区，基本不动
            { 0.40f, 0.72f, 0.16f, 0.58f },     // 按钮区，逐渐加深
            { 0.72f, 1.00f, 0.58f, 0.46f },     // 底部回浅一点，别黑成一块
        };

        for (const Seg& s : segs)
        {
            const int y0 = (int)(H * s.y0);
            const int y1 = (int)(H * s.y1);
            DrawRectangleGradientV(0, y0, (int)W, y1 - y0,
                                   Color{ 0, 0, 0, (unsigned char)(s.a0 * 255.0f) },
                                   Color{ 0, 0, 0, (unsigned char)(s.a1 * 255.0f) });
        }
    }
};
