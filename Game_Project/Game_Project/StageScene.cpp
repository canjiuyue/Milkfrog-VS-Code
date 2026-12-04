#include <iostream>

#include "StageScene.h"
#include "SceneManager.h"
#include "Options.h"

using namespace std;

extern Options g_Options;

namespace
{
constexpr float kSwayPush   = 180.0f;
constexpr float kSwayReturn =  40.0f; 
float Drift(float value, bool negKey, bool posKey, float limit, float dt)
{
    if (negKey == posKey)
    {
        if (value < 0.0f) value += kSwayReturn * dt;
        if (value > 0.0f) value -= kSwayReturn * dt;
        if (value > -1.0f && value < 1.0f) value = 0.0f;
    }
    else if (negKey)value -= kSwayPush * dt;
    else value += kSwayPush * dt;

    if (value < -limit) value = -limit;
    if (value >  limit) value =  limit;
    return value;
}
}

StageScene::StageScene(SceneManager* sm, const string& t) : manager(sm), title(t) {}

void StageScene::OnEnter()
{
    GT = 0;

    cout << title << " Entered" << endl;
    buttons.clear();
    player_pos = { 600.0f,900.0f };
    buttons.emplace_back(50, 50, 200, 50, "Back", [this]() { m_switch_to_level = true; });

    bgTex = LoadTexture("..\\resource\\StageScene.png");
    bgY = 0.0f;
    bgSway = 0.0f;
    bgSwayY = 0.0f;
}

void StageScene::Update(float dt)
{
    GT++;
    for (auto& btn : buttons) btn.Update();

    const float speed = 300.0f;
    if (IsKeyDown(KEY_W)) player_pos.y -= speed * dt;
    if (IsKeyDown(KEY_A)) player_pos.x -= speed * dt;
    if (IsKeyDown(KEY_S)) player_pos.y += speed * dt;
    if (IsKeyDown(KEY_D)) player_pos.x += speed * dt;
    if (player_pos.x > 1200.0f)player_pos.x = 1200.0f;
    if (player_pos.y > 1200.0f)player_pos.y = 1200.0f;
    if (player_pos.x < 0.0f)player_pos.x = 0.0f;
    if (player_pos.y < 0.0f)player_pos.y = 0.0f;
    

    if (IsKeyDown(KEY_SPACE) || g_Options.auto_fire) 
    {
        if (GT % 5 == 0) {
            player_bullet.push_back({ player_pos ,500.0f ,4.0f ,YELLOW });
        }
    }

    for (int i = 0; i < player_bullet.size(); i++)
    {
        if (player_bullet[i].location.y < 0)player_bullet.erase(player_bullet.begin() + i);
        player_bullet[i].location.y -= player_bullet[i].speed * dt;
    }
    


    if (bgTex.width > 0.0f)
    {
        bgY += 120.0f * dt;                             
        while (bgY >= bgTex.height) bgY -= bgTex.height;
        //加入一些神秘的视角晃动
        bgSway  = Drift(bgSway,  IsKeyDown(KEY_A), IsKeyDown(KEY_D), 40.0f, dt);
        bgSwayY = Drift(bgSwayY, IsKeyDown(KEY_W), IsKeyDown(KEY_S), 60.0f, dt);
    }

    if (IsKeyPressed(KEY_ESCAPE)) m_switch_to_level = true;

    if (m_switch_to_level)
    {
        manager->SwitchTo(SceneName::Level);
        m_switch_to_level = false;
    }
}

void StageScene::Draw()
{
    //画背景
    if (bgTex.width > 0.0f)
    {
        const int x = (int)((GetScreenWidth() - bgTex.width) * 0.5f + bgSway);

        const float period = (float)bgTex.height;
        float total = bgY + bgSwayY;
        while (total >= period) total -= period;
        while (total < 0.0f)    total += period;

        DrawTexture(bgTex, x, (int)(total - period), WHITE);
        DrawTexture(bgTex, x, (int)total, WHITE);
    }


    //string t = title;
    //int w = MeasureText(t.c_str(), 60);
    //DrawText(t.c_str(), (1200 - w) / 2, 200, 60, RED);

    //const string tip = "Gameplay goes here...";
    //DrawText(tip.c_str(), 400, 400, 30, WHITE);

    const string _GT = "GT: " + std::to_string(GT);
    DrawText(_GT.c_str(), 1000, 80, 28, RED);

    for (auto& btn : buttons)
    {
        btn.Draw();
    }




    //画自机
    DrawCircleV(player_pos, 12.0f, SKYBLUE);
    DrawCircleV(player_pos, 8.0f, RED);


    for (int i = 0; i < player_bullet.size(); i++)
    {
        DrawCircleV(player_bullet[i].location, player_bullet[i].radius, player_bullet[i].color);
    }
}

void StageScene::OnExit() {
    if (bgTex.width > 0.0f) UnloadTexture(bgTex);
    bgTex = Texture2D{};
}
