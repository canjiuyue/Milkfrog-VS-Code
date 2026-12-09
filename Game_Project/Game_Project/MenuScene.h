#pragma once

#include <vector>

#include "Scene.h"
#include "Button.h"
#include "Backdrop.h"

using namespace std;

class SceneManager;

class MenuScene : public Scene
{
private:
    vector<Button> buttons;
    bool m_switch_to_character_selection = false;
    bool m_switch_to_load = false;
    bool m_switch_to_options = false;
    SceneManager* manager;

    Backdrop backdrop;      // shared image + sway + scrim

public:
    MenuScene(SceneManager* sm);

    void SetSway(float x, float y) { backdrop.Freeze(x, y); }   // screenshot hook

    void OnEnter() override;

    void Update(float dt) override;

    void Draw() override;

    void OnExit() override;
};
