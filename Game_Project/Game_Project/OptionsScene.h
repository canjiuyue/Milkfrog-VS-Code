#pragma once

#include <vector>

#include "Scene.h"
#include "Button.h"

using namespace std;

class SceneManager;

class OptionsScene : public Scene
{
private:
    bool m_switch_to_menu = false;
    vector<Button> buttons;
    SceneManager* manager;

    bool auto_fire = false;//每次在cpp里初始化，从硬盘读取setting详细信息;

public:
    OptionsScene(SceneManager* sm);

    void OnEnter() override;

    void Update(float dt) override;

    void Draw() override;

    void OnExit() override;
};
