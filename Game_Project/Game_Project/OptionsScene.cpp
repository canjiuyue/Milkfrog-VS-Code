#include <iostream>

#include "OptionsScene.h"
#include "Options.h"
#include "SceneManager.h"
#include "Assets.h"

using namespace std;

OptionsScene::OptionsScene(SceneManager* sm) : manager(sm) {}

void OptionsScene::OnEnter()
{
    cout << "Options Scene Entered" << endl;
    buttons.clear();

    buttons.emplace_back(50, 50, 200, 50, "Back", [this]() { m_switch_to_menu = true; });
}

void OptionsScene::Update(float dt)
{
    for (auto& btn : buttons)
    {
        btn.Update();
    }

    if (IsKeyPressed(KEY_ESCAPE))
    {
        m_switch_to_menu = true;
    }

    if (m_switch_to_menu)
    {
        manager->SwitchTo(SceneName::Menu);
        m_switch_to_menu = false;
    }
}

void OptionsScene::Draw()
{
    string t = "Game Settings";
    Assets& A = Assets::Get();
    const Vector2 sz = A.Measure(t.c_str(), 60);
    A.Text(t.c_str(), (1200 - sz.x) * 0.5f, 200.0f, 60.0f, RED);

    for (auto& btn : buttons)
    {
        btn.Draw();
    }
}

void OptionsScene::OnExit() {}
