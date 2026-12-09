#pragma once
// 极简的 TexturePacker JSON 图集加载器（东方 th06 主仓库分发的那种格式：
// sprites/player02.png + sprites/player02.json）。
//
// 为什么不引第三方 JSON 库：这个文件是工具自动生成的，结构固定且平坦，
// 只需要在文本里扫 "frame" / "duration" 两个键再取键后的第一个整数就够。
// 因为它是"先找键、再跳过空白和冒号、然后取数字"，所以对缩进和换行完全免疫。

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <raylib.h>

// 一个带帧动画的精灵。
//
// 字段：
//   tex       —— 图集贴图（所有帧共用一张）。
//   frames    —— 每一帧在图集里的源矩形（像素坐标）。
//   frameTime —— 每帧持续多少秒（由 JSON 里的 duration 毫秒换算而来）。
//   pivot     —— 判定点在精灵内部的相对位置（0..1）；默认 (0.5, 0.62)，
//                即"水平居中、纵向偏下"，让脚底接近判定点。
struct AnimSprite
{
    Texture2D               tex{};
    std::vector<Rectangle>  frames;
    float                   frameTime = 0.1f;
    Vector2                 pivot{ 0.5f, 0.62f };
};

namespace tpatlas
{

// 在 json 文本里找到 key，返回它后面第一个整数的值。
//
// 参数：
//   p   —— 起始搜索位置（通常是整段 JSON 的开头）。
//   key —— 要查找的键名（带引号，例如 "\"x\""）。
// 返回：键后面的整数值；找不到键返回 0。
// 关键细节：必须跳过键与数字之间的 `": "`（冒号 + 空格），
//           否则 atoi(": 26") 会解析成 0，导致所有帧宽高都是 0。
inline int IntAfter(const char* p, const char* key)
{
    const char* k = std::strstr(p, key);
    if (k == nullptr) return 0;
    k += std::strlen(key);
    while (*k == ' ' || *k == '\t' || *k == '\n' || *k == '\r' || *k == ':') ++k;
    return std::atoi(k);
}

// 从整段 JSON 里解析出所有帧矩形，并算出每帧的持续时间。
//
// 参数：
//   json —— 完整的 JSON 文本（不以 '\0' 结尾也能用，内部靠 strstr 步进）。
//   out  —— 输出参数：解析到的帧矩形数组，函数内部会先清空它。
// 返回：每帧持续的秒数（所有帧 duration 的平均值 / 1000）；
//       解析不到 duration 时返回 0.1 秒（10fps 的兜底值）。
// 说明：每次找到 "frame" 之后，紧跟的 x/y/w/h 就属于这一帧——
//       这是 TexturePacker 数组格式的固定排布。
inline float ParseFrames(const char* json, std::vector<Rectangle>& out)
{
    out.clear();
    float totalMs = 0.0f;
    int   count = 0;

    // 步进 7 = strlen("\"frame\"")，避免重复匹配同一个键
    for (const char* p = json; (p = std::strstr(p, "\"frame\"")) != nullptr; p += 7)
    {
        const int x = IntAfter(p, "\"x\"");
        const int y = IntAfter(p, "\"y\"");
        const int w = IntAfter(p, "\"w\"");
        const int h = IntAfter(p, "\"h\"");
        if (w > 0 && h > 0)                 // 宽高非法的条目直接丢弃
        {
            out.push_back(Rectangle{ (float)x, (float)y, (float)w, (float)h });
        }
    }

    for (const char* p = json; (p = std::strstr(p, "\"duration\"")) != nullptr; p += 10)
    {
        const int d = IntAfter(p, "\"duration\"");
        if (d > 0) { totalMs += (float)d; ++count; }
    }

    return (count > 0) ? (totalMs / (float)count / 1000.0f) : 0.1f;
}

} // namespace tpatlas

// 加载一套动画精灵：PNG 图集 + JSON 描述。
//
// 参数：
//   out      —— 输出参数：加载结果。函数开头会先把它重置为空。
//   pngPath  —— 图集 PNG 路径（相对当前工作目录）。
//   jsonPath —— 帧描述 JSON 路径。
// 返回：
//   成功 —— true，out 里 tex / frames / frameTime 都有效。
//   失败 —— false，且 out 已被重置（tex.id == 0）；
//           两种情况：PNG 打不开，或 JSON 里一帧都没解析出来。
//           调用方遇到失败应当退回占位美术，不要直接绘制。
inline bool LoadAnimSprite(AnimSprite& out, const char* pngPath, const char* jsonPath)
{
    out = AnimSprite{};

    out.tex = LoadTexture(pngPath);
    if (out.tex.id == 0) return false;
    // 双线性：本工程的精灵已做过羽化处理，POINT 采样会让软边出现硬台阶
    SetTextureFilter(out.tex, TEXTURE_FILTER_BILINEAR);

    char* json = LoadFileText(jsonPath);
    if (json == nullptr)
    {
        UnloadTexture(out.tex);             // 注意：前面已经加载了纹理，必须回收
        out = AnimSprite{};
        return false;
    }

    out.frameTime = tpatlas::ParseFrames(json, out.frames);
    UnloadFileText(json);

    if (out.frames.empty())
    {
        UnloadTexture(out.tex);
        out = AnimSprite{};
        return false;
    }
    return true;
}

// 卸载动画精灵，把结构体清回初始状态。
//
// 参数：s —— 要卸载的对象。纹理 id 为 0 时只做清零，不会误卸载。
inline void UnloadAnimSprite(AnimSprite& s)
{
    if (s.tex.id != 0) UnloadTexture(s.tex);
    s = AnimSprite{};
}

// 按时间播放动画，并以判定点为锚绘制。
//
// 参数：
//   s      —— 动画精灵。
//   hitbox —— 判定点坐标（屏幕坐标）。
//   scale  —— 缩放倍数；1.0 = 帧的原始像素大小。
//   time   —— 累计时间（秒），函数内部用 time / frameTime 取模选帧，
//             所以调用方只要一直传"游戏总时长"即可，不用自己管帧索引。
//   tint   —— 着色（可用 Fade 半透明、或染色做受击闪白）。
// 说明：绘制前会先在背后叠一层偏移 2px 的加色副本，
//       让深色精灵在深色背景上也能看出轮廓。
inline void DrawAnimSprite(const AnimSprite& s, Vector2 hitbox, float scale,
                           float time, Color tint)
{
    if (s.tex.id == 0 || s.frames.empty()) return;

    const int n = (int)s.frames.size();
    // frameTime 非法时退回 0.1 秒，避免除零
    int idx = (int)(time / (s.frameTime > 0.001f ? s.frameTime : 0.1f)) % n;
    if (idx < 0) idx += n;                  // 时间是负数时修正为合法下标

    const Rectangle src = s.frames[idx];
    const float w = src.width * scale;
    const float h = src.height * scale;

    // pivot 决定判定点落在帧内哪个位置：0.62 表示"从上往下 62% 处"
    const Rectangle dst{ hitbox.x - w * s.pivot.x, hitbox.y - h * s.pivot.y, w, h };

    // 背后的加色副本：把精灵和背景分离
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(s.tex, src,
                   Rectangle{ dst.x - 2.0f, dst.y - 2.0f, dst.width + 4.0f, dst.height + 4.0f },
                   Vector2{ 0, 0 }, 0.0f, Fade(WHITE, 0.20f));
    EndBlendMode();

    DrawTexturePro(s.tex, src, dst, Vector2{ 0, 0 }, 0.0f, tint);
}
