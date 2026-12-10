#pragma once
// 全部程序化美术都在这里：一个头文件、一个 namespace、零状态。
//
// 三条踩坑换来的规矩：
//   1. 光晕外圈的颜色必须是 Fade(c, 0.0f)，不能用 BLANK。BLANK 是
//      (0,0,0,0)，渐变过程会把 RGB 也一起压暗，光晕变成一圈脏灰，
//      在深色背景上几乎看不见。
//   2. 光晕层一律用 BLEND_ADDITIVE（光叠加）。用普通 alpha 混合画柔光，
//      等于在画面上糊一层灰。
//   3. 描边用深色 Fade(BLACK, ...)，不要用白色：白圈像贴纸边框，
//      暗边才有"体积感"。

#include <cmath>

#include <raylib.h>

namespace Art
{

// 把 v 限制在 [lo, hi]。三参数都是 float，返回夹取后的值。
// 之所以自己写一个：Sway 里有个同名的私有静态函数，避免依赖顺序混乱。
inline float ClampF(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

// 画一团柔光（光晕）。
//
// 参数：
//   p        —— 圆心坐标。
//   radius   —— 光晕半径（像素），越大越散。
//   c        —— 光的颜色（色相），alpha 会被重新指定。
//   strength —— 中心强度 0..1，1 最亮。
// 说明：外圈用 Fade(c, 0.0f) 而不是 BLANK，见文件头第 1 条。
inline void Glow(Vector2 p, float radius, Color c, float strength)
{
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(p, radius, Fade(c, strength), Fade(c, 0.0f));
    EndBlendMode();
}

// 画一圈"带光晕的环"，常用于弹幕、判定点、选中提示。
//
// 参数：
//   p        —— 圆心。
//   radius   —— 环的外半径（像素）；内半径取 0.82 倍。
//   c        —— 颜色。
//   strength —— 强度 0..1，同时控制光晕与环的亮度。
inline void GlowRing(Vector2 p, float radius, Color c, float strength)
{
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(p, radius * 1.15f, Fade(c, strength * 0.6f), Fade(c, 0.0f));
    DrawRing(p, radius * 0.82f, radius, 0.0f, 360.0f, 40, Fade(c, strength));
    EndBlendMode();
}

// ------------------------------------------------------------------ text ---

// 伪加粗文字：同一段文字向右偏移 1px 再画一遍。
//
// 参数：
//   f       —— 字体（必须是已烘焙码点的 Font，例如 Assets::Title()）。
//   text    —— UTF-8 字符串，码点必须在该字体的图集里，否则画成 '?'。
//   pos     —— 左上角坐标。
//   size    —— 字号（像素）。
//   spacing —— 额外字距（像素）。
//   c       —— 颜色。
// 说明：不需要额外的 Bold 字体文件；换成真正的 Bold TTF 后，
//       这个函数可以退化成一次 DrawTextEx。
inline void DrawTextBold(Font f, const char* text, Vector2 pos, float size, float spacing, Color c)
{
    DrawTextEx(f, text, Vector2{ pos.x + 1.0f, pos.y }, size, spacing, c);
    DrawTextEx(f, text, pos, size, spacing, c);
}

// 朝一个"连续目标值"匀速逼近，手感与 Drift() 一致。
//
// 参数：
//   value  —— 当前值。
//   target —— 想要到达的目标值（可以是鼠标/摇杆算出来的连续量）。
//   limit  —— 绝对值上限，超过就夹住。
//   speed  —— 逼近速度（单位/秒），越大越快。
//   dt     —— 上一帧耗时（秒）。
// 返回：逼近后的新值。与"每帧插值"的区别是它会精确落在目标上，
//       不会在目标附近来回抖动。
inline float DriftToward(float value, float target, float limit, float speed, float dt)
{
    const float step = speed * dt;

    if (value < target) value = ((value + step) > target) ? target : (value + step);
    else if (value > target) value = ((value - step) < target) ? target : (value - step);

    if (value < -limit) value = -limit;
    if (value >  limit) value =  limit;
    return value;
}

// ---------------------------------------------------------------- bullets --

// 圆形子弹：带脉动、暗边和高光。
//
// 参数：
//   p    —— 圆心。
//   r    —— 半径（像素），内部会按 time 做 ±10% 的脉动。
//   body —— 弹体颜色。
//   t    —— 时间（秒），用于脉动相位；传常量则完全不脉动。
inline void DrawBulletRound(Vector2 p, float r, Color body, float t)
{
    const float pulse = 1.0f + 0.10f * std::sin(t * 12.0f);
    r *= pulse;

    Glow(p, r * 2.4f, body, 0.55f);

    DrawCircleV(p, r + 1.5f, Fade(BLACK, 0.65f));            // 暗描边 = 体积感
    DrawCircleV(p, r, body);
    DrawCircleV(Vector2{ p.x - r * 0.28f, p.y - r * 0.28f }, r * 0.30f,
                Fade(WHITE, 0.55f));                          // 柔光高光，不是死白
}

// 发光弹：以光晕为主、弹体很淡，用来做"能量弹"。
//
// 参数：
//   p    —— 圆心。
//   r    —— 弹体半径（像素）。
//   body —— 颜色。
//   t    —— 时间（秒），控制光晕呼吸。
inline void DrawBulletGlow(Vector2 p, float r, Color body, float t)
{
    const float breathe = 0.5f + 0.15f * std::sin(t * 6.0f);

    Glow(p, r * 3.2f, body, breathe);
    DrawCircleV(p, r + 1.0f, Fade(BLACK, 0.55f));
    DrawCircleV(p, r, body);
    DrawCircleV(p, r * 0.55f, Fade(WHITE, 0.75f));
}

// 菱形弹（4 边形）。
//
// 参数：
//   p    —— 中心。
//   r    —— 外接圆半径（像素）。
//   rot  —— 旋转角（度）。
//   body —— 颜色。
inline void DrawBulletDiamond(Vector2 p, float r, float rot, Color body)
{
    Glow(p, r * 2.6f, body, 0.45f);

    DrawPoly(p, 4, r + 1.5f, rot, Fade(BLACK, 0.60f));
    DrawPoly(p, 4, r, rot, body);
    DrawCircleV(p, r * 0.28f, Fade(WHITE, 0.45f));
}

// 六边形弹。
//
// 参数：
//   p    —— 中心。
//   r    —— 外接圆半径（像素）。
//   rot  —— 旋转角（度）。
//   body —— 颜色。
inline void DrawBulletHex(Vector2 p, float r, float rot, Color body)
{
    Glow(p, r * 2.4f, body, 0.40f);

    DrawPoly(p, 6, r + 1.5f, rot, Fade(BLACK, 0.60f));
    DrawPoly(p, 6, r, rot, body);
    DrawCircleV(p, r * 0.30f, Fade(WHITE, 0.40f));
}

// 子弹拖尾：在上一帧位置与当前位置之间拉两条加色亮线，再补一个弹头。
//
// 参数：
//   prev —— 上一帧位置。
//   now  —— 当前位置。
//   r    —— 弹体半径（像素），线宽按它换算。
//   body —— 颜色。
inline void DrawBulletTrail(Vector2 prev, Vector2 now, float r, Color body)
{
    BeginBlendMode(BLEND_ADDITIVE);
    DrawLineEx(prev, now, r * 1.6f, Fade(body, 0.22f));
    DrawLineEx(prev, now, r * 0.8f, Fade(body, 0.35f));
    EndBlendMode();

    DrawBulletRound(now, r, body, 0.0f);
}

// -------------------------------------------------------------- effects ----

// 爆炸冲击波：随时间扩张的环 + 光晕 + 中心亮点。
//
// 参数：
//   p —— 爆心。
//   t —— 进度 0..1（0 = 刚炸，1 = 结束）。调用方负责在 t>=1 时把特效移除。
//   c —— 颜色。
inline void DrawBurst(Vector2 p, float t, Color c)
{
    const float r = 10.0f + 74.0f * t;      // 半径随时间放大
    const float a = 1.0f - t;               // 亮度随时间衰减

    Glow(p, r * 1.05f, c, a * 0.75f);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawRing(p, r * 0.74f, r * 0.90f, 0.0f, 360.0f, 48, Fade(c, a * 0.95f));
    EndBlendMode();

    DrawCircleV(p, r * 0.16f * (1.0f - t) + 1.0f, Fade(WHITE, a * 0.85f));
}

// 枪口闪光：自机开火那一瞬间画在炮口位置。
//
// 参数：
//   p     —— 炮口坐标。
//   power —— 强度 0..1 左右，控制光晕半径与亮点大小。
inline void DrawMuzzle(Vector2 p, float power)
{
    Glow(p, 26.0f * power, YELLOW, 0.85f);
    DrawCircleV(p, 5.5f * power, Fade(RAYWHITE, 0.9f));
}

// ------------------------------------------------------------- entities ----

// 画一张固定帧的贴图精灵（不做动画）。
//
// 参数：
//   tex    —— 贴图；id 为 0 时直接返回（缺图不报错）。
//   center —— 判定点位置（屏幕坐标）。
//   scale  —— 缩放倍数，1.0 = 原始像素大小。
// 说明：以"判定点"为锚，纵向按 0.62 比例上移，让脚底大致落在地面线上；
//       背后先叠一层偏移 2px 的加色副本，用来把深色精灵从深色背景里剥出来。
inline void DrawPlayerSprite(Texture2D tex, Vector2 center, float scale)
{
    if (tex.id == 0) return;

    const float w = tex.width * scale;
    const float h = tex.height * scale;
    const Rectangle src{ 0.0f, 0.0f, (float)tex.width, (float)tex.height };
    const Rectangle dst{ center.x - w * 0.5f, center.y - h * 0.62f, w, h };

    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(tex, src, Rectangle{ dst.x - 2.0f, dst.y - 2.0f, dst.width + 4.0f, dst.height + 4.0f },
                   Vector2{ 0, 0 }, 0.0f, Fade(WHITE, 0.22f));
    EndBlendMode();

    DrawTexturePro(tex, src, dst, Vector2{ 0, 0 }, 0.0f, WHITE);
}

// 画一个三角形占位飞船（没有素材时顶替自机）。
//
// 参数：
//   p    —— 判定点位置。
//   r    —— 尺寸基准（像素），船体各顶点都按它换算。
//   hull —— 机身颜色。
inline void DrawShipPlaceholder(Vector2 p, float r, Color hull)
{
    // 尾焰：加色、同色相收尾
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(Vector2{ p.x, p.y + r * 1.15f }, r * 1.05f,
                       Fade(ORANGE, 0.75f), Fade(ORANGE, 0.0f));
    EndBlendMode();

    const Vector2 nose{ p.x, p.y - r * 1.5f };
    const Vector2 left{ p.x - r * 0.9f, p.y + r * 0.6f };
    const Vector2 right{ p.x + r * 0.9f, p.y + r * 0.6f };

    DrawTriangle(left, right, nose, hull);
    DrawTriangleLines(left, right, nose, Fade(BLACK, 0.55f));   // 暗边，不是白边
    DrawCircleV(Vector2{ p.x, p.y + r * 0.15f }, 2.5f, RED);    // 判定点
}

// 画一个圆形杂兵（无素材时顶替敌人）。
//
// 参数：
//   p    —— 中心。
//   r    —— 半径（像素）。
//   body —— 体色。
//   t    —— 时间（秒），用于轻微呼吸。
inline void DrawEnemyBody(Vector2 p, float r, Color body, float t)
{
    const float breathe = 1.0f + 0.05f * std::sin(t * 3.0f);
    r *= breathe;

    Glow(p, r * 2.0f, body, 0.45f);

    DrawCircleV(p, r, Fade(body, 0.95f));
    DrawCircleV(p, r, Fade(BLACK, 0.0f));
    DrawRing(p, r * 0.72f, r, 0.0f, 360.0f, 32, Fade(BLACK, 0.45f));  // 内阴影
    DrawCircleV(p, r * 0.20f, Fade(WHITE, 0.70f));
}

// 画一个东方红魔乡风格的 P 道具：红色菱形方块 + 白边 + 中心 P 字。
//
// 参数：
//   p —— 中心位置（屏幕坐标）。
//   r —— 半径（像素），决定方块大小。
//   t —— 时间（秒），用于轻微呼吸缩放。
inline void DrawPowerItem(Vector2 p, float r, float t)
{
    const float breathe = 1.0f + 0.06f * std::sin(t * 4.0f);
    r *= breathe;

    Glow(p, r * 2.4f, RED, 0.5f);                          // 红色光晕

    DrawPoly(p, 4, r * 1.18f, 0.0f, Fade(WHITE, 0.95f));   // 白色描边菱形
    DrawPoly(p, 4, r, 0.0f, RED);                          // 红色本体
    DrawPoly(p, 4, r * 0.55f, 0.0f, Fade(MAROON, 0.9f));   // 暗红内芯

    const int fs = (int)(r * 1.15f);
    const int tw = MeasureText("P", fs);
    DrawText("P", (int)(p.x - tw / 2), (int)(p.y - fs * 0.62f), fs, WHITE);
}

// 心形字体（Segoe UI Emoji 的 U+1F5A4 实心爱心），全局加载一次。
extern Font g_heartFont;

inline void DrawHeart(Vector2 p, float r, Color c)
{
    Glow(p, r * 0.75f, c, 0.22f);                       // 柔光垫底
    if (g_heartFont.texture.id != 0)
    {
        const char* heart = "\xF0\x9F\x96\xA4";        // UTF-8: U+1F5A4 🖤
        const int tw = (int)MeasureTextEx(g_heartFont, heart, r * 2.0f, 0).x;
        DrawTextEx(g_heartFont, heart,
            Vector2{ p.x - tw * 0.5f, p.y - r * 1.05f },
            r * 2.0f, 0, c);
    }
    else
    {
        // 兜底：字体加载失败时用几何图形画个心
        DrawCircleV(Vector2{ p.x - r * 0.32f, p.y - r * 0.22f }, r * 0.42f, c);
        DrawCircleV(Vector2{ p.x + r * 0.32f, p.y - r * 0.22f }, r * 0.42f, c);
        DrawTriangle(Vector2{ p.x - r * 0.70f, p.y - r * 0.02f },
            Vector2{ p.x + r * 0.70f, p.y - r * 0.02f },
            Vector2{ p.x, p.y + r * 0.80f }, c);
    }
}



// ------------------------------------------------------------------ UI -----

// 半透明圆角面板（HUD 底板、信息框）。
//
// 参数：r —— 面板矩形（屏幕坐标）。
inline void DrawPanel(Rectangle r)
{
    DrawRectangleRounded(r, 0.08f, 8, Fade(BLACK, 0.72f));
    DrawRectangleRoundedLinesEx(r, 0.08f, 8, 1.5f, Fade(SKYBLUE, 0.45f));
}

// 进度条 / 血条。
//
// 参数：
//   r     —— 轨道矩形。
//   ratio —— 填充比例 0..1，超出会被夹住。
inline void DrawBar(Rectangle r, float ratio)
{
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    DrawRectangleRounded(r, 1.0f, 8, Fade(DARKGRAY, 0.65f));

    if (ratio > 0.0f)
    {
        const Rectangle fill{ r.x, r.y, r.width * ratio, r.height };
        DrawRectangleRounded(fill, 1.0f, 8, RED);

        // 顶部加一条白色渐变，给填充部分增加上亮下暗的材质感
        BeginBlendMode(BLEND_ADDITIVE);
        DrawRectangleGradientV((int)r.x, (int)r.y, (int)(r.width * ratio), (int)r.height,
                               Fade(WHITE, 0.25f), Fade(WHITE, 0.0f));
        EndBlendMode();
    }

    DrawRectangleRoundedLinesEx(r, 1.0f, 8, 1.5f, Fade(WHITE, 0.30f));
}

// ------------------------------------------------------------------ fx ------

// 复合魔法阵：同心环 + 放射刻度 + 反向旋转多边形 + 符文点。
//
// 参数：
//   c       —— 圆心。
//   radius  —— 外半径（像素），其余各层都按它换算。
//   angle   —— 旋转角（度）。传"时间 * 角速度"即可转动。
//   alpha   —— 整体不透明度 0..1；作为背景层建议 0.35~0.6。
//   col     —— 线条颜色。
//   flicker —— 闪烁系数 0..1（1 = 最亮）。用两个不同频率的正弦叠加，
//              单频闪烁像呼吸灯，双频才像"能量不稳定"。
// 说明：各层转速与方向都不同（外层正向、六边形反向、内四边更快），
//       单层旋转只是个转盘，多层反向才有"法阵"的感觉。
inline void DrawMagicCircle(Vector2 c, float radius, float angle, float alpha,
                            Color col, float flicker)
{
    const int   seg = 96;                   // 圆环分段数，越大越圆
    const float a   = alpha * flicker;

    // 三圈同心环
    DrawRingLinesEx(c, radius * 0.975f, radius, 0.0f, 360.0f, seg, 2.0f, Fade(col, a));
    DrawRingLinesEx(c, radius * 0.700f, radius * 0.712f, 0.0f, 360.0f, seg, 1.4f, Fade(col, a * 0.8f));
    DrawRingLinesEx(c, radius * 0.430f, radius * 0.438f, 0.0f, 360.0f, seg, 1.0f, Fade(col, a * 0.65f));

    // 24 条放射刻度，每 3 条加长加粗一次，形成节奏
    for (int i = 0; i < 24; ++i)
    {
        const float deg = angle + i * 15.0f;
        const float r   = deg * 3.14159265f / 180.0f;
        const Vector2 d{ std::cos(r), std::sin(r) };
        const bool  longTick = (i % 3 == 0);
        const float r0 = radius * (longTick ? 0.775f : 0.845f);
        DrawLineEx(Vector2{ c.x + d.x * r0, c.y + d.y * r0 },
                   Vector2{ c.x + d.x * radius * 0.965f, c.y + d.y * radius * 0.965f },
                   longTick ? 2.0f : 1.0f, Fade(col, a * (longTick ? 0.9f : 0.55f)));
    }

    // 反向旋转的多边形：六边形 + 倒三角
    DrawPolyLinesEx(c, 6, radius * 0.655f, -angle * 0.55f, 1.4f, Fade(col, a * 0.85f));
    DrawPolyLinesEx(c, 3, radius * 0.655f, -angle * 0.55f + 30.0f, 1.2f, Fade(col, a * 0.55f));
    DrawPolyLinesEx(c, 4, radius * 0.470f, angle * 0.9f, 1.0f, Fade(col, a * 0.45f));

    // 沿内圈分布的 12 个符文点，转动方向与主阵不同
    for (int i = 0; i < 12; ++i)
    {
        const float deg = -angle * 0.4f + i * 30.0f;
        const float r   = deg * 3.14159265f / 180.0f;
        const float rr  = radius * 0.560f;
        DrawCircleV(Vector2{ c.x + std::cos(r) * rr, c.y + std::sin(r) * rr },
                    radius * 0.008f + 1.0f, Fade(col, a * 0.75f));
    }
}

// 把一张纹理按 cover 方式铺进一个矩形：等比放大到刚好铺满，裁掉溢出部分，
// 绝不拉伸变形。
//
// 参数：
//   t     —— 贴图；id 为 0 或尺寸非法时直接返回。
//   area  —— 目标矩形（通常传整个窗口）。
//   swayX —— 水平额外偏移（像素），用于视差晃动。
//   swayY —— 垂直额外偏移（像素）。
//   tint  —— 着色（可用 Fade 调透明度）。
inline void DrawCover(Texture2D t, Rectangle area, float swayX, float swayY, Color tint)
{
    if (t.id == 0 || t.width <= 0 || t.height <= 0) return;

    const float sx = area.width  / (float)t.width;
    const float sy = area.height / (float)t.height;
    const float sc = (sx > sy) ? sx : sy;       // 取大的比例 => 铺满

    const float w = t.width * sc;
    const float h = t.height * sc;

    const Rectangle dst{ area.x + (area.width - w) * 0.5f + swayX,
                         area.y + (area.height - h) * 0.5f + swayY, w, h };
    DrawTexturePro(t, Rectangle{ 0, 0, (float)t.width, (float)t.height }, dst,
                   Vector2{ 0, 0 }, 0.0f, tint);
}

// ------------------------------------------------------------- backdrop ----

// 程序化星空：一批随机分布的星点向下流动。
//
// 参数：
//   area  —— 绘制区域。
//   t     —— 时间（秒），控制流动速度。
//   count —— 星点数量，40~120 比较合适。
//   seed  —— 随机种子；相同种子每帧生成同一批星星（必须固定，
//            否则每帧重抽，星星会乱闪）。
inline void DrawStarfield(Rectangle area, float t, int count, unsigned seed)
{
    unsigned s = seed ? seed : 1u;

    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < count; ++i)
    {
        // 线性同余伪随机：每个参数（x/y/速度/亮度）各抽一次
        s = s * 1103515245u + 12345u; const float x0 = (float)((s >> 16) & 0x7FFF) / 32767.0f;
        s = s * 1103515245u + 12345u; const float y0 = (float)((s >> 16) & 0x7FFF) / 32767.0f;
        s = s * 1103515245u + 12345u; const float sp = 25.0f + (float)((s >> 16) & 0x1F) * 4.0f;
        s = s * 1103515245u + 12345u; const float br = 0.20f + (float)((s >> 8) & 0x3F) / 63.0f * 0.80f;

        const float x = area.x + x0 * area.width;
        const float y = area.y + std::fmod(y0 * area.height + t * sp, area.height);  // 循环
        const float sz = 1.0f + br * 1.8f;

        DrawRectangleV(Vector2{ x, y }, Vector2{ sz, sz }, Fade(RAYWHITE, br * 0.9f));
    }
    EndBlendMode();
}

// 扫描线滤镜：每隔 3 像素画一条 1px 暗线，模拟老式 CRT。
//
// 参数：
//   area  —— 覆盖区域。
//   alpha —— 线的不透明度，0.03~0.08 为宜，太浓会糊掉画面。
inline void DrawScanlines(Rectangle area, float alpha)
{
    for (int y = (int)area.y; y < (int)(area.y + area.height); y += 3)
    {
        DrawRectangle((int)area.x, y, (int)area.width, 1, Fade(BLACK, alpha));
    }
}

} // namespace Art
