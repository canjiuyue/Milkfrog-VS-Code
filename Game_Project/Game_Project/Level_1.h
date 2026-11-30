#pragma once

#include "Scene.h"
#include "raylib.h"

class SceneManager;

class Level_1Scene : public Scene
{
private:
    SceneManager* manager;

    Texture2D bgObject;
    bool bgMark;
    const char* bgPath;

    float bgOffsetY = 0.0f;      
    float bgSpeed = 100.0f;

    bool m_switch_to_level = false;

public:
    Level_1Scene(SceneManager* sm);

    void OnEnter() override;
    void Update(float dt) override;
    void Draw() override;
    void OnExit() override;
};