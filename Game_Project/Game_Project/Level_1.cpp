#include "Level_1.h"
#include "SceneManager.h"

Level_1Scene::Level_1Scene(SceneManager* sm) : manager(sm), bgObject{ 0 }, bgMark(false), bgPath(nullptr){}

void Level_1Scene::OnEnter()
{
    TraceLog(LOG_INFO, "Level 1 Entered");
    if (bgMark)
    {
        UnloadTexture(bgObject);
        bgMark = false;
    }

    bgPath = "../resource/LevelScene.png";

    if (bgMark)
    {
        UnloadTexture(bgObject);
        bgMark = false;
    }

    bgObject = LoadTexture(bgPath);
    bgMark = (bgObject.id != 0);

    if (bgMark)
        TraceLog(LOG_INFO, "背景加载成功: %dx%d", bgObject.width, bgObject.height);
    else
        TraceLog(LOG_WARNING, "背景加载失败: %s", bgPath);
}

void Level_1Scene::Update(float dt)
{
        bgOffsetY += bgSpeed * dt;
    if (bgMark && bgOffsetY >= bgObject.height)
    {
        bgOffsetY -= bgObject.height;
    }

    if (IsKeyPressed(KEY_ESCAPE))
        m_switch_to_level = true;

    if (m_switch_to_level)
    {
        manager->SwitchTo(SceneName::Level);
        m_switch_to_level = false;
    }
}

void Level_1Scene::Draw()
{
    if (bgMark)
    {
        float screenW = (float)GetScreenWidth();
        float screenH = (float)GetScreenHeight();
        float scale = screenW / bgObject.width;
        float drawW = screenW;
        float drawH = bgObject.height * scale;

        Rectangle src = { 0, 0, (float)bgObject.width, (float)bgObject.height };
        Rectangle dst1 = { 0, bgOffsetY - drawH, drawW, drawH };
        DrawTexturePro(bgObject, src, dst1, Vector2{ 0, 0 }, 0.0f, WHITE);
        Rectangle dst2 = { 0, bgOffsetY, drawW, drawH };
        DrawTexturePro(bgObject, src, dst2, Vector2{ 0, 0 }, 0.0f, WHITE);
        if (drawH * 2 < screenH)
        {
            Rectangle dst3 = { 0, bgOffsetY + drawH, drawW, drawH };
            DrawTexturePro(bgObject, src, dst3, Vector2{ 0, 0 }, 0.0f, WHITE);
        }
    }
    else
    {
        DrawText("Background load failed!", 50, 50, 30, RED);
    }
}

void Level_1Scene::OnExit()
{
    if (bgMark)
    {
        UnloadTexture(bgObject);
        bgMark = false;
    }
}