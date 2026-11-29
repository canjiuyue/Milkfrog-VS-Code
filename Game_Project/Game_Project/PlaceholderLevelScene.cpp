#include <iostream>

#include "PlaceholderLevelScene.h"
#include "SceneManager.h"

using namespace std;

PlaceholderLevelScene::PlaceholderLevelScene(SceneManager* sm, const string& t) : manager(sm), title(t) {}

void PlaceholderLevelScene::OnEnter()
{
    cout << title << " Entered" << endl;
    buttons.clear();
    player_pos = { 600.0f,900.0f };
    buttons.emplace_back(50, 50, 200, 50, "Back", [this]() { m_switch_to_level = true; });
}

void PlaceholderLevelScene::Update(float dt)
{
    for (auto& btn : buttons)
    {
        btn.Update();
    }

    const float speed = 300.0f;

    if (IsKeyDown(KEY_W))
    {
        player_pos.y -= speed * dt;
    }if (IsKeyDown(KEY_A))
    {
        player_pos.x -= speed * dt;
    }if (IsKeyDown(KEY_S))
    {
        player_pos.y += speed * dt;
    }if (IsKeyDown(KEY_D))
    {
        player_pos.x += speed * dt;
    }



    if (IsKeyPressed(KEY_ESCAPE))
    {
        m_switch_to_level = true;
    }

    if (m_switch_to_level)
    {
        manager->SwitchTo(SceneName::Level);
        m_switch_to_level = false;
    }
}

void PlaceholderLevelScene::Draw()
{
    string t = title;
    int w = MeasureText(t.c_str(), 60);
    DrawText(t.c_str(), (1200 - w) / 2, 200, 60, RED);
    const char* tip = "Gameplay goes here...";
    DrawText(tip, 400, 400, 30, WHITE);

    for (auto& btn : buttons)
    {
        btn.Draw();
    }

    DrawCircleV(player_pos, 12.0f, SKYBLUE);
    DrawCircleV(player_pos, 8.0f, RED);
}

void PlaceholderLevelScene::OnExit() {}
