#pragma once

#include <string>
#include <vector>

#include "Scene.h"
#include "Button.h"

using namespace std;

class SceneManager;

class StageScene : public Scene
{
private:
    bool m_switch_to_level = false;
    vector<Button> buttons;
    SceneManager* manager;
    string title;

    Vector2 player_pos{};

    Texture2D bgTex{};
    float     bgY = 0.0f;
    float     bgSway = 0.0f;
    float     bgSwayY = 0.0f;

    unsigned long long GAME_TICK = 0;

public:
    StageScene(SceneManager* sm, const string& t);

    void OnEnter() override;

    void Update(float dt) override;

    void Draw() override;

    void OnExit() override;
};
