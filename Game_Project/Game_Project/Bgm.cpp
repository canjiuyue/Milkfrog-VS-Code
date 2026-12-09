#include "Bgm.h"

#include <string>
#include <vector>

#include <raylib.h>

#include "Options.h"

namespace
{

std::vector<std::string> g_tracks;      // 扫描到的曲目完整路径
Music  g_music{};                       // 当前这一首（流式）
bool   g_loaded = false;                // g_music 是否有效
int    g_last   = -1;                   // 上一首的下标，用来避免连播同一首
float  g_volume = 0.7f;                 // BGM 专用的音量系数

// 读选项里的音量，并统一成 0..1。无参数。
//
// 为什么要做这层容错：Options.volume 可能是 0..1（浮点比例），也可能是
// 0..100（百分比），取决于当初是谁写的 INI。这里用"大于 1 就除以 100"
// 的简单规则同时兼容两种情况，避免音量被放大 100 倍。
float OptionsVolume()
{
    float v = g_Options.volume;
    if (v > 1.0f) v /= 100.0f;
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    return v;
}

// 计算最终音量 = BGM 系数 * 选项音量。无参数，返回 0..1。
float EffectiveVolume()
{
    return g_volume * OptionsVolume();
}

} // namespace

// 扫描目录并收集曲目。参数与返回值见 Bgm.h 的声明。
//
// 实现要点：
//   - LoadDirectoryFiles 会把目录里所有条目都列出来（含子目录），
//     所以这里用 IsFileExtension 过滤，而不是依赖 filter 参数的通配符解析。
//   - 用完必须 UnloadDirectoryFiles，raylib 内部是 malloc 出来的字符串数组。
bool Bgm::Init(const char* dir)
{
    g_tracks.clear();

    FilePathList list = LoadDirectoryFiles(dir);
    for (unsigned i = 0; i < list.count; ++i)
    {
        const char* p = list.paths[i];
        if (IsFileExtension(p, ".mp3") || IsFileExtension(p, ".flac") ||
            IsFileExtension(p, ".ogg") || IsFileExtension(p, ".wav"))
        {
            g_tracks.push_back(p);
        }
    }
    UnloadDirectoryFiles(list);

    TraceLog(LOG_INFO, "bgm: %d tracks in %s", (int)g_tracks.size(), dir);
    return !g_tracks.empty();
}

// 随机换一首并播放。无参数、无返回值。
//
// 关键顺序（不能颠倒）：
//   1. 上一首必须 StopMusicStream 之后才 UnloadMusicStream——
//      直接 Unload 一个正在播放的流在部分后端上会崩。
//   2. 先随机出下标再 Load；Load 失败就退回"没有当前曲目"的状态。
//   3. LoadMusicStream 返回的 Music 若 ctxData 为空，说明文件打不开
//      （常见原因：路径不对、格式不支持），此时不能调 Play。
void Bgm::PlayRandom()
{
    if (g_tracks.empty())
    {
        return;
    }

    if (g_loaded)
    {
        StopMusicStream(g_music);
        UnloadMusicStream(g_music);
        g_loaded = false;
    }

    int idx = GetRandomValue(0, (int)g_tracks.size() - 1);

    // 避免连播同一首：只有一首时不可能，所以先判断数量；
    // guard 防止极端情况下死循环。
    if (g_tracks.size() > 1)
    {
        int guard = 0;
        while (idx == g_last && ++guard < 16)
        {
            idx = GetRandomValue(0, (int)g_tracks.size() - 1);
        }
    }
    g_last = idx;

    g_music = LoadMusicStream(g_tracks[idx].c_str());
    if (g_music.ctxData == nullptr)
    {
        TraceLog(LOG_WARNING, "bgm: failed to load %s", g_tracks[idx].c_str());
        return;
    }

    g_loaded = true;
    g_music.looping = true;                 // 单曲循环，切场景才换
    SetMusicVolume(g_music, EffectiveVolume());
    PlayMusicStream(g_music);

    TraceLog(LOG_INFO, "bgm: now playing %s", GetFileName(g_tracks[idx].c_str()));
}

// 每帧推进音频流。无参数、无返回值。
// 漏调这个函数的表现是"没声音"，而不是报错。
void Bgm::Update()
{
    if (g_loaded)
    {
        UpdateMusicStream(g_music);
    }
}

// 设置 BGM 音量系数。参数 v 会被夹到 0..1；正在播放时立即生效。
void Bgm::SetVolume(float v)
{
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    g_volume = v;
    if (g_loaded)
    {
        SetMusicVolume(g_music, EffectiveVolume());
    }
}

// 停止并释放当前曲目。无参数。必须在 CloseAudioDevice() 之前调用。
void Bgm::Shutdown()
{
    if (g_loaded)
    {
        StopMusicStream(g_music);
        UnloadMusicStream(g_music);
        g_loaded = false;
    }
}

// 返回曲目表大小。无参数。用于启动时确认目录扫描结果。
int Bgm::Count()
{
    return (int)g_tracks.size();
}
