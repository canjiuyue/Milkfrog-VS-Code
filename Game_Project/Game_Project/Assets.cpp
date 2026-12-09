#include "Assets.h"

#include <algorithm>

// 取全局唯一实例。无参数。
// 原理：函数内静态对象，首次调用时构造，之后一直复用；C++11 起线程安全。
Assets& Assets::Get()
{
    static Assets instance;
    return instance;
}

namespace
{

// 从 UTF-8 文本里提取出要烘焙的码点集合。
//
// 参数：text —— UTF-8 字符串，可以含换行；传 nullptr 表示只要 ASCII。
// 返回值：排好序、去重后的 int 码点数组。
//
// 处理顺序很重要：
//   1. 先固定放入 32..126（95 个可打印 ASCII）——数字、字母、标点必须有，
//      否则连 "Level 1" 这种纯英文都会缺字。
//   2. 再用 GetCodepointNext 逐字符走一遍 UTF-8，得到汉字码点。
//      GetCodepointNext 会告诉本次消耗了几个字节，必须按它推进指针，
//      否则多字节字符会被拆错。
//   3. 最后排序去重：raylib 遇到重复码点会烘出重复字形，白白占图集。
std::vector<int> CodepointsFromUtf8(const char* text)
{
    std::vector<int> cps;
    for (int c = 32; c < 127; ++c)
    {
        cps.push_back(c);
    }

    for (const char* p = text; p != nullptr && *p != '\0';)
    {
        int size = 0;
        const int cp = GetCodepointNext(p, &size);
        if (cp > 0)
        {
            cps.push_back(cp);
        }
        if (size <= 0)
        {
            break;                  // 非法 UTF-8，直接停，避免死循环
        }
        p += size;
    }

    std::sort(cps.begin(), cps.end());
    cps.erase(std::unique(cps.begin(), cps.end()), cps.end());
    return cps;
}

} // namespace

// 初始化资源目录与字体。必须在 InitWindow 之后调用。
//
// 参数含义见 Assets.h 的声明。这里只补充实现上的取舍：
//   - 结尾分隔符统一补成 '/'，这样 Path() 直接字符串拼接即可。
//   - 字库表读不到时退化成"只有 ASCII"，并打一条 WARNING，不中断游戏。
//   - 24px 和 48px 各烘一份：图集是固定像素尺寸烘出来的，用别的字号绘制
//     等于缩放位图，所以按字号分档，而不是一份字体画所有大小。
bool Assets::Init(const std::string& resDir, const std::string& fontRel, const std::string& charsRel)
{
    root = resDir;
    if (!root.empty() && root.back() != '/' && root.back() != '\\')
    {
        root += '/';
    }

    std::vector<int> cps;
    {
        // LoadFileText 返回 malloc 的缓冲区，必须配 UnloadFileText 释放
        char* chars = LoadFileText(Path(charsRel).c_str());
        if (chars != nullptr)
        {
            cps = CodepointsFromUtf8(chars);
            UnloadFileText(chars);
        }
        else
        {
            TraceLog(LOG_WARNING, "charset file missing: %s (ASCII only)", Path(charsRel).c_str());
            cps = CodepointsFromUtf8(nullptr);
        }
    }

    uiFont    = LoadCjk(Path(fontRel), 24, cps);
    titleFont = LoadCjk(Path(fontRel), 48, cps);
    ready     = fontOwned;

    return ready;
}

// 加载一份中文字体并烘焙指定码点。私有成员，只由 Init 调用。
//
// 参数：
//   fullPath —— 字体文件完整路径。
//   size     —— 烘焙字号（像素），决定图集里字形多大。
//   cps      —— 需要烘焙的码点列表（ASCII + 汉字）。
// 返回：
//   成功 —— 新的 Font，其 texture 是自动打包好的灰度图集，
//           glyphs[] 存码点/笔位，recs[] 存每个字形在图集里的 UV 矩形。
//   失败 —— raylib 内置字体（只有 95 个 ASCII 字形），并置 fontOwned=false，
//           避免 Shutdown 时误删内置字体。
Font Assets::LoadCjk(const std::string& fullPath, int size, const std::vector<int>& cps)
{
    if (!FileExists(fullPath.c_str()))
    {
        TraceLog(LOG_WARNING, "font missing: %s", fullPath.c_str());
        return GetFontDefault();
    }

    // 第三个参数是码点数组：不传（或传 0 个数）只会加载默认 95 个 ASCII，
    // 这就是"汉字显示成问号"最常见的根因。
    Font font = LoadFontEx(fullPath.c_str(), size, cps.data(), (int)cps.size());
    if (font.texture.id == 0)
    {
        TraceLog(LOG_WARNING, "font load failed: %s", fullPath.c_str());
        return GetFontDefault();
    }

    fontOwned = true;
    // 双线性：字形边缘有灰度过渡，POINT 采样会让它出现硬锯齿
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    TraceLog(LOG_INFO, "font %s @%dpx, %d glyphs", fullPath.c_str(), size, (int)cps.size());
    return font;
}

// 释放全部纹理与字体。无参数、无返回值。
// 时序：必须在 CloseWindow 之前调用，因为 UnloadTexture 需要 GL 上下文。
void Assets::Shutdown()
{
    for (auto& pair : cache)
    {
        if (pair.second.tex.id != 0)
        {
            UnloadTexture(pair.second.tex);
        }
    }
    cache.clear();

    if (fontOwned)                  // 内置字体不是我们加载的，不能 Unload
    {
        UnloadFont(uiFont);
        UnloadFont(titleFont);
        fontOwned = false;
    }

    uiFont = Font{};
    titleFont = Font{};
    ready = false;
}

// 按相对路径取纹理，带缓存与缺失占位。
//
// 参数：relPath —— 相对资源根目录的路径，例如 "menu_bg.png"。
// 返回：成功返回纹理句柄；失败返回 8x8 洋红占位图并标记 missing。
//
// 为什么要有洋红占位而不是返回空纹理：
//   直接返回 id=0 的纹理去绘制，屏幕上什么都没有，你无法判断是"路径错了"
//   还是"这块本来就没画"。洋红色一眼就能看出"这里缺图"。
Texture2D Assets::Tex(const std::string& relPath)
{
    const auto found = cache.find(relPath);
    if (found != cache.end())
    {
        return found->second.tex;
    }

    Slot slot;
    slot.path = Path(relPath);
    slot.tex  = LoadTexture(slot.path.c_str());

    if (slot.tex.id == 0)
    {
        Image placeholder = GenImageColor(8, 8, MAGENTA);
        slot.tex     = LoadTextureFromImage(placeholder);
        slot.missing = true;
        UnloadImage(placeholder);           // 已上传显存，CPU 侧图像可以释放
        TraceLog(LOG_WARNING, "texture missing, magenta placeholder: %s", slot.path.c_str());
    }
    else
    {
        slot.stamp = GetFileModTime(slot.path.c_str());
    }

    cache.emplace(relPath, slot);
    return slot.tex;
}

// 每帧检查纹理是否被外部改动，实现热重载。无参数、无返回值。
//
// 两条分支：
//   1. missing —— 之前文件不存在。每帧探一次 FileExists，出现了就加载。
//   2. 正常    —— 比较文件修改时间，变了就卸载重载。
// 这样美术在游戏运行时覆盖图片，切回窗口就能看到新图，不用重启。
void Assets::PollHotReload()
{
    for (auto& pair : cache)
    {
        Slot& slot = pair.second;

        if (slot.missing)
        {
            // 美术在游戏运行期间把文件补上了
            if (!FileExists(slot.path.c_str()))
            {
                continue;
            }
            UnloadTexture(slot.tex);
            slot.tex = LoadTexture(slot.path.c_str());
            if (slot.tex.id != 0)
            {
                slot.missing = false;
                slot.stamp   = GetFileModTime(slot.path.c_str());
                TraceLog(LOG_INFO, "picked up %s", slot.path.c_str());
            }
            continue;
        }

        const int now = GetFileModTime(slot.path.c_str());
        if (now <= 0 || now == slot.stamp)
        {
            continue;                   // 读不到时间戳或没变，都不动
        }

        UnloadTexture(slot.tex);
        slot.tex   = LoadTexture(slot.path.c_str());
        slot.stamp = now;
        TraceLog(LOG_INFO, "reloaded %s", slot.path.c_str());
    }
}

// ---------------------------------------------------------------- text -----

// 画一段文字。全工程唯一的文字出口。
//
// 参数：
//   text   —— UTF-8 字符串，码点必须在字库表里。
//   x, y   —— 左上角坐标（像素，可为小数实现亚像素定位）。
//   size   —— 字号（像素）；>=32 走 48px 图集，否则走 24px 图集。
//   color  —— 颜色（含 alpha）。
//   bold   —— 伪加粗开关：把同一段文字在右下方向逐次偏移叠画，模拟加粗。
void Assets::Text(const char* text, float x, float y, float size, Color color,
                  bool bold) const
{
    const Font& f = (size >= 32.0f) ? titleFont : uiFont;
    if (f.texture.id == 0 || text == nullptr) return;

    // 字距取字号的 2%：24px 时约 0.48px，48px 时约 0.96px，
    // 视觉上接近"没有额外字距"，但能避免相邻字形贴边。
    const float spacing = size * 0.02f;

    if (!bold)
    {
        DrawTextEx(f, text, Vector2{ x, y }, size, spacing, color);
        return;
    }

    // 伪加粗：偏移量随字号放大（size/32），小于 1px 时强制取 1px，
    // 否则小字号的偏移会被抗锯齿抹平，看不出加粗。
    // 画四遍：右下各偏移一次 + 原位一次，相当于把字形"加厚"一个方向。
    const float t = (size / 32.0f < 1.0f) ? 1.0f : (size / 32.0f);
    DrawTextEx(f, text, Vector2{ x + t, y }, size, spacing, color);
    DrawTextEx(f, text, Vector2{ x, y + t }, size, spacing, color);
    DrawTextEx(f, text, Vector2{ x + t, y + t }, size, spacing, color);
    DrawTextEx(f, text, Vector2{ x, y }, size, spacing, color);
}

// 量一段文字的包围盒，用于居中与排版。
//
// 参数：
//   text —— UTF-8 字符串。
//   size —— 字号（像素），分档规则与 Text 完全一致，保证"量"和"画"对得上。
// 返回：{ 宽度, 高度 }（像素）；字体不可用时返回 {0,0}。
Vector2 Assets::Measure(const char* text, float size) const
{
    const Font& f = (size >= 32.0f) ? titleFont : uiFont;
    if (f.texture.id == 0 || text == nullptr) return Vector2{ 0, 0 };
    return MeasureTextEx(f, text, size, size * 0.02f);
}
