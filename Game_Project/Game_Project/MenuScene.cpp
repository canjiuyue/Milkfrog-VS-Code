#include <iostream>

#include "MenuScene.h"
#include "SceneManager.h"
#include "Assets.h"
#include "art_recipes.h"
#include "Sway.h"
#include "Backdrop.h"

using namespace std;

namespace
{
// 10% overscan: the sway needs room, otherwise an edge would show
constexpr float kMenuOverscan = 1.10f;
}

MenuScene::MenuScene(SceneManager* sm) : manager(sm) {}

void MenuScene::OnEnter()
{
    cout << "MenuScene Loaded" << endl;
    buttons.clear();

    float btnWidth = 300;
    float btnHeight = 60;
    float startX = (1200 - btnWidth) / 2;
    float startY = 400;
    float gap = 80;

    buttons.emplace_back(startX, startY, btnWidth, btnHeight, "Start", [this]() { m_switch_to_character_selection = true; });
    buttons.emplace_back(startX, startY + gap, btnWidth, btnHeight, "Load", [this]() { m_switch_to_load = true; });
    buttons.emplace_back(startX, startY + gap * 2, btnWidth, btnHeight, "Options",[this]() { m_switch_to_options = true; });
    buttons.emplace_back(startX, startY + gap * 3, btnWidth, btnHeight, "Quit", []() { CloseWindow(); });
}

void MenuScene::Update(float dt)
{
    backdrop.Update(dt);

for (auto& btn : buttons)
    {
        btn.Update();
    }

    if (m_switch_to_character_selection)
    {
        manager->SwitchTo(SceneName::CharacterSelection);
        m_switch_to_character_selection = false;
    }
    else if (m_switch_to_load)
    {
        manager->SwitchTo(SceneName::Load);
        m_switch_to_load = false;
    }
    else if (m_switch_to_options)
    {
        manager->SwitchTo(SceneName::Options);
        m_switch_to_options = false;
    }
}

void MenuScene::Draw()
{
    Assets& A = Assets::Get();
    const float W = (float)GetScreenWidth();
    const float H = (float)GetScreenHeight();

    backdrop.Draw();

    // ---- title ----
    const string t = "Touhou Red Magic Castle";
    const Vector2 sz = A.Measure(t.c_str(), 60);
    const Vector2 pos{ (W - sz.x) * 0.5f, H * 0.17f };

    Art::Glow(Vector2{ W * 0.5f, pos.y + sz.y * 0.5f }, sz.x * 0.55f,
              Color{ 255, 60, 70, 255 }, 0.22f);
    Art::DrawTextBold(A.Title(), t.c_str(), pos, 60.0f, 2.0f, Color{ 255, 92, 96, 255 });

    for (auto& btn : buttons)
    {
        btn.Draw();
    }
}

void MenuScene::OnExit() {}
