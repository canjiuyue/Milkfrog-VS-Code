#pragma once
// Assets 负责管理 GPU 侧的共享资源：纹理和字体。
//
// 为什么它是类而不是一组自由函数：它确实"有状态"——已加载的纹理缓存、
// 热重载用的文件时间戳；也有"时序约束"——必须在 InitWindow 之后 Init、
// 在 CloseWindow 之前 Shutdown。而纯绘制的配方（Glow、DrawMagicCircle 等）
// 没有任何状态，所以留在 namespace Art 里做自由函数。

#include <string>
#include <unordered_map>
#include <vector>

#include <raylib.h>

class Assets
{
public:
    // 取全局唯一实例（函数内静态对象，首次调用时构造）。
    // 没有参数；只保证"只有一个"，不负责初始化，真正干活的是 Init。
    static Assets& Get();

    // 初始化资源目录与字体。必须在 InitWindow 之后调用（构造纹理要 GL 上下文）。
    //
    // 参数：
    //   resDir   —— 资源根目录，带不带结尾分隔符都行，内部会补成 '<dir>/'。
    //                之后所有相对路径都拼在这个前缀后面。
    //   fontRel  —— 字体文件相对 resDir 的路径，例如 "fonts/kaiti.ttf"。
    //   charsRel —— 字库表（UTF-8 文本）相对 resDir 的路径，例如 "cjk_chars.txt"。
    //                这个文件逐字符列出了游戏可能显示的所有汉字。源码里一律
    //                不写汉字（MSVC 会按 GBK 读无 BOM 的源文件），中文全部
    //                从这里运行时读入。
    //
    // 返回值：成功返回 true；字体缺失时返回 false，此时 Text/Measure 会退化成
    //         raylib 内置字体（只能显示 95 个 ASCII，汉字会画成问号）。
    bool Init(const std::string& resDir,
              const std::string& fontRel,
              const std::string& charsRel);

    // 释放全部纹理与字体。必须在 CloseWindow 之前调用，否则 GL 资源无人回收。
    // 无参数、无返回值；可重复调用（内部有 fontOwned / cache 清空保护）。
    void Shutdown();

    // 按相对路径取纹理，带缓存。同一个路径第二次调用不再读盘。
    //
    // 参数：
    //   relPath —— 相对 resDir 的路径，例如 "menu_bg.png"、"chara/reimu_hd.png"。
    // 返回值：
    //   成功 —— 已上传到显存的 Texture2D（.id 非 0）。
    //   失败 —— 一张 8x8 的洋红占位图，并打一条 WARNING 日志；同时标记为
    //           missing，PollHotReload 每帧会重试，文件补上后无需重启即可显示。
    // 注意：返回值请当作"句柄"用，不要 UnloadTexture——所有权归 Assets。
    Texture2D Tex(const std::string& relPath);

    // 每帧调用一次（放在 Update 里，不要放 Draw 里）。无参数、无返回值。
    // 作用：检查所有已缓存纹理的文件修改时间，变了就重新加载；
    //       之前缺失的纹理如果文件出现了，也在这里补上。
    // 代价：每个纹理一次 GetFileModTime，纹理不多时可以忽略。
    void PollHotReload();

    // 正文用字体（烘焙尺寸 24px）。无参数。
    // 用 >= 32 的字号绘制会走 Title()，这条界线在 Text/Measure 里写死。
    const Font& Ui() const    { return uiFont; }

    // 标题用字体（烘焙尺寸 48px）。无参数。
    const Font& Title() const { return titleFont; }

    // 画一段文字，是全工程唯一的文字出口（按钮、标题、HUD 都走这里）。
    //
    // 参数：
    //   text   —— UTF-8 字符串。里面的每个码点必须出现在 charsRel 那个字库表里，
    //             否则那一个字会画成 '?'（raylib 的缺字回退行为）。
    //   x, y   —— 左上角起点坐标，单位像素（浮点，允许 .5 之类的亚像素位置）。
    //   size   —— 字号（像素）。>=32 用 Title 字体，其余用 Ui 字体；
    //             建议直接用 24 或 48，与烘焙尺寸一致时最锐利。
    //   color  —— 文字颜色（含 alpha）。
    //   bold   —— 是否伪加粗，默认 true。实现的原理是把同一段文字按
    //             右下方向多次偏移绘制，叠出厚度；TTF 本身不带 bold 开关。
    // 副作用：会在内部临时切换绘制状态，但不会改变外部混合模式。
    void    Text(const char* text, float x, float y, float size, Color color,
                 bool bold = true) const;

    // 量一段文字占多大，用于居中/排版。与 Text 用同一套字体和字距算法，
    // 所以"量出来的宽度"和"画出来的宽度"始终一致。
    //
    // 参数：
    //   text —— UTF-8 字符串。
    //   size —— 字号（像素），与 Text 的分档规则相同。
    // 返回值：{ 宽度, 高度 }，单位像素；字体不可用时返回 {0,0}。
    Vector2 Measure(const char* text, float size) const;

    // 把相对路径拼成可直接给 raylib 的完整路径（root + rel）。无副作用。
    // 参数 rel 为相对 resDir 的路径；返回值是拼接后的字符串。
    std::string Path(const std::string& rel) const { return root + rel; }

    // 禁止拷贝：它持有 GPU 资源，复制会导致重复释放。
    Assets(const Assets&) = delete;
    Assets& operator=(const Assets&) = delete;

private:
    Assets() = default;
    ~Assets() = default;

    // 缓存里的一条记录：纹理句柄 + 磁盘路径 + 上次加载时的文件时间戳 +
    // 是否处于"文件缺失"状态（决定了 PollHotReload 走重试还是重载分支）。
    struct Slot
    {
        Texture2D   tex{};
        std::string path;
        int         stamp   = 0;
        bool        missing = false;
    };

    // 加载一份中文字体。私有，仅供 Init 调用。
    //
    // 参数：
    //   fullPath —— 字体文件的完整路径（已经拼过 Path）。
    //   size     —— 烘焙字号，决定图集里字形的像素尺寸。
    //   cps      —— 需要烘焙的码点列表；不在列表里的字符运行时无法显示。
    // 返回值：成功返回已烘焙的 Font；文件缺失或加载失败返回 raylib 内置字体。
    Font LoadCjk(const std::string& fullPath, int size, const std::vector<int>& cps);

    std::string root;                                  // 资源根目录（带结尾分隔符）
    std::unordered_map<std::string, Slot> cache;       // relPath -> 纹理槽
    Font uiFont{};                                     // 24px 正文
    Font titleFont{};                                  // 48px 标题
    bool fontOwned = false;                            // false = 当前用的是内置字体，不要 Unload
    bool ready     = false;                            // Init 是否成功过
};
