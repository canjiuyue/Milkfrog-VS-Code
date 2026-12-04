#pragma once

#include <string>
#include <vector>
#include <deque>

#include "Scene.h"
#include "Button.h"

using namespace std;

class SceneManager;
struct player_bullet
{
    Vector2 location{};
    float speed = 500.0f;
    float radius = 2.0f;
    Color color = RED;
};

class StageScene : public Scene
{
private:
    bool m_switch_to_level = false;
    vector<Button> buttons;
    SceneManager* manager;
    string title;

    Vector2 player_pos{};

    deque<player_bullet> player_bullet;

    Texture2D bgTex{};
    float     bgY = 0.0f;
    float     bgSway = 0.0f;
    float     bgSwayY = 0.0f;

    unsigned long long GT = 0;

public:
    StageScene(SceneManager* sm, const string& t);

    void OnEnter() override;

    void Update(float dt) override;

    void Draw() override;

    void OnExit() override;
};
