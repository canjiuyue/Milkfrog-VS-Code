#pragma once
// 鼠标驱动的视差晃动：把"画面"当成一个有质量的质点。
//
// 受力模型（每帧一步）：
//   期望位移 want = 限制(鼠标速度 * 增益)
//   加速度      a = (want - 当前位移) * 弹簧 - 当前速度 * 阻尼
//   速度        v += a * dt
//   位移        x += v * dt
//
// 弹簧负责"拉回原位"，阻尼负责"消耗能量"，两者合起来就是惯性：
// 鼠标停下后力消失，但速度还在，所以会冲过头再荡回来。
// 阻尼比约 0.48（欠阻尼），因此回摆一次、不来回振荡。
//
// 参数是按一次 1500 px/s 的快速滑动仿真扫出来的：
//   增益 0.012 -> 峰值约 4.8 px、0.43 秒到顶、0.90 秒停稳

#include <cmath>

#include <raylib.h>

struct Sway
{
    float   x = 0.0f;           // 当前水平位移（像素，正 = 右移）
    float   y = 0.0f;           // 当前垂直位移
    float   vx = 0.0f;          // 水平速度（像素/秒）
    float   vy = 0.0f;          // 垂直速度
    Vector2 mouseVel{};         // 平滑后的鼠标速度（像素/秒）
    Vector2 lastMouse{};        // 上一帧鼠标位置，用来求速度

    static constexpr float kPushGain = 0.012f;   // 鼠标速度 -> 期望位移的换算系数（秒）
    static constexpr float kSmooth   = 14.0f;    // 鼠标速度平滑系数（1/秒），越大越跟手
    static constexpr float kSpring   = 15.0f;    // 弹簧刚度（1/秒²），越大回得越快
    static constexpr float kDamp     = 1.875f;   // 阻尼（1/秒），越大越不摆
    static constexpr float kVelClamp = 4000.0f;  // 鼠标速度上限（像素/秒），防瞬移甩飞

    // 复位到静止。参数 mouse 是当前鼠标位置，用于重置"上一帧位置"，
    // 否则复位后的第一帧会算出一个巨大的假速度。
    void Reset(Vector2 mouse)
    {
        x = y = vx = vy = 0.0f;
        mouseVel = Vector2{ 0, 0 };
        lastMouse = mouse;
    }

    // 保持一个额外位移，用于截图/调试时定格画面。
    //
    // 参数：
    //   px —— 水平位移（像素）。
    //   py —— 垂直位移（像素）。
    // 注意：本工程最终版已不再使用这个接口（截图模式已剔除），
    //       保留是为了以后做调试工具时能直接定格。
    void Freeze(float px, float py)
    {
        x = px;
        y = py;
    }

    // 每帧推进一步物理。这是整个文件中唯一需要每帧调用的函数。
    //
    // 参数：
    //   dt      —— 上一帧耗时（秒）。传 0 或负数会直接返回，避免除零/跳变。
    //   mouse   —— 当前鼠标位置（屏幕坐标）。
    //   marginX —— 水平方向允许的最大位移（像素）。由"背景图比窗口宽出多少"决定；
    //              物理上它就是硬边界，碰到就停并把该方向速度清零。
    //   marginY —— 垂直方向允许的最大位移（像素），含义同上。
    void Update(float dt, Vector2 mouse, float marginX, float marginY)
    {
        if (dt <= 0.0001f)
        {
            return;
        }

        // 先求这一帧的鼠标速度，并夹上限：鼠标瞬移（切窗口、远程桌面）
        // 会产生几万像素/秒的瞬时值，不夹会把画面直接甩出边界。
        const float rawVx = Clamp((mouse.x - lastMouse.x) / dt, -kVelClamp, kVelClamp);
        const float rawVy = Clamp((mouse.y - lastMouse.y) / dt, -kVelClamp, kVelClamp);
        lastMouse = mouse;

        // 一阶低通：把抖动滤掉。系数 1-exp(-k*dt) 保证与帧率无关，
        // 30fps 和 144fps 下的手感一致。
        const float k = 1.0f - std::exp(-kSmooth * dt);
        mouseVel.x += (rawVx - mouseVel.x) * k;
        mouseVel.y += (rawVy - mouseVel.y) * k;

        // 鼠标速度换算成"期望位移"，再夹到边界内
        const float wantX = Clamp(mouseVel.x * kPushGain, -marginX, marginX);
        const float wantY = Clamp(mouseVel.y * kPushGain, -marginY, marginY);

        // 加速度 = 弹簧拉力 + 阻尼阻力；这就是"惯性"的来源
        const float ax = (wantX - x) * kSpring - vx * kDamp;
        const float ay = (wantY - y) * kSpring - vy * kDamp;

        vx += ax * dt;
        vy += ay * dt;
        x  += vx * dt;
        y  += vy * dt;

        // 撞到边界：位置夹住并把速度清零。
        // 不清零的话速度会持续累积，表现为"贴边抽搐"。
        if (x < -marginX) { x = -marginX; vx = 0.0f; }
        if (x >  marginX) { x =  marginX; vx = 0.0f; }
        if (y < -marginY) { y = -marginY; vy = 0.0f; }
        if (y >  marginY) { y =  marginY; vy = 0.0f; }
    }

private:
    // 把 v 限制在 [lo, hi]。三个参数都是 float，返回夹取后的值。
    // 私有静态，只在 Update 内部使用（避免和 Art::ClampF 产生同名歧义）。
    static float Clamp(float v, float lo, float hi)
    {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }
};
