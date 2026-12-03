#define _CRT_SECURE_NO_WARNINGS

#include "Options.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <raylib.h>

namespace
{
    void Trim(char* s)
    {
        char* p = s;
        while (*p == ' ' || *p == '\t') ++p;
        if (p != s) memmove(s, p, strlen(p) + 1);

        size_t n = strlen(s);
        while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
        {
            s[--n] = '\0';
        }
    }

} // namespace

void Load_Options(const char* path) {
    if (!FileExists(path))return;

    char* text = LoadFileText(path);
    if (text == nullptr)return;

    for (char* line = strtok(text, "\n"); line != nullptr; line = strtok(nullptr, "\n"))
    {
        if (line[0] == ';' || line[0] == '#') continue;

        char* eq = strchr(line, '=');
        if (eq == nullptr) continue;

        *eq = '\0';
        char* key = line;
        char* val = eq + 1;
        Trim(key);
        Trim(val);

        if (key[0] == '\0') continue;

        if (strcmp(key, "auto_fire") == 0)
        {
            g_Options.auto_fire = (strcmp(val, "1") == 0 || strcmp(val, "true") == 0);
        }
        else if (strcmp(key, "volume") == 0)
        {
            const float v = (float)atof(val);
            if (v >= 0.0f && v <= 1.0f) g_Options.volume = v;
        }else if (strcmp(key, "show_gametick") == 0)
        {
            g_Options.show_gametick = (strcmp(val, "1") == 0 || strcmp(val, "true") == 0);
        }
    }

    UnloadFileText(text);
}

void SettingsSave(const char* path)
{
    char buf[256];
    snprintf(buf, sizeof(buf),
        "; Game_Project settings\n"
        "auto_fire=%d\n"
        "volume=%.3f\n"
        "show_gametick=%d\n",
        g_Options.auto_fire ? 1 : 0, g_Options.volume, g_Options.show_gametick ? 1 : 0);

    if (!SaveFileText(path, buf))
    {
        TraceLog(LOG_WARNING, "settings save failed: %s", path);
    }
}
