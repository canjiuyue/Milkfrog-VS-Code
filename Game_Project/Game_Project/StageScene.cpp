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
    enemy_bullets.clear();
    srand((unsigned int)GetTime());//随机种子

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
            player_bullets.push_back({ player_pos ,500.0f ,4.0f ,YELLOW });
        }
    }

    for (int i = (int)player_bullets.size() - 1; i >= 0; --i)
    {
        player_bullets[i].location.y -= player_bullets[i].speed * dt;
        if (player_bullets[i].location.y < 0) player_bullets.erase(player_bullets.begin() + i);
    }
    
    spawn_time += dt;
    if (spawn_time >= 1.2f)
    {
        spawn_time = 0.0f;

        Enemy e{};
        e.location.x = 100.0f + (float)GetRandomValue(0, 999);
        e.location.y = -30.0f;

        float dir = (GetRandomValue(0, 1) == 0) ? -1.0f : 1.0f;
        e.velocity.x = dir * (60.0f + (float)GetRandomValue(0, 59));
        e.velocity.y = 120.0f;

        e.radius = 16.0f;
        e.hp = 1.0f;
        e.color = MAROON;
        enemy.push_back(e);
    }

    for (int i = (int)enemy.size() - 1; i >= 0; --i)
    {
        Enemy& e = enemy[i];
        e.location.x += e.velocity.x * dt;
        e.location.y += e.velocity.y * dt;

        if (e.location.x < e.radius)
        {
            e.location.x = e.radius;
            e.velocity.x = -e.velocity.x;
        }
        if (e.location.x > GetScreenWidth() - e.radius)
        {
            e.location.x = GetScreenWidth() - e.radius;
            e.velocity.x = -e.velocity.x;
        }

        e.shoot_timer += dt;
        if (e.shoot_timer >= 1.0f)
        {
            e.shoot_timer = 0.0f;

            enemy_bullet b{};
            b.location = e.location;
            b.velocity.x = 0.0f;
            b.velocity.y = 200.0f; 
            enemy_bullets.push_back(b);
        }
        if (e.location.y > GetScreenHeight() + 40.0f)
        {
            enemy.erase(enemy.begin() + i);
        }
    }

    for (int i = (int)enemy.size() - 1; i >= 0; --i)
    {
        Enemy& e = enemy[i];

        for (int j = (int)player_bullets.size() - 1; j >= 0; --j)
        {
            const  auto& b = player_bullets[j];

            float dx = e.location.x - b.location.x;
            float dy = e.location.y - b.location.y;
            float r = e.radius + b.radius;

            if (dx * dx + dy * dy <= r * r)
            {
                player_bullets.erase(player_bullets.begin() + j);
                enemy.erase(enemy.begin() + i);
                break;
            }
        }
    }

    for (int i = (int)enemy_bullets.size() - 1; i >= 0; --i)
    {
        enemy_bullets[i].location.x += enemy_bullets[i].velocity.x * dt;
        enemy_bullets[i].location.y += enemy_bullets[i].velocity.y * dt;

        if (enemy_bullets[i].location.y > GetScreenHeight() + 20.0f ||
            enemy_bullets[i].location.x < -20.0f ||
            enemy_bullets[i].location.x > GetScreenWidth() + 20.0f)
        {
            enemy_bullets.erase(enemy_bullets.begin() + i);
        }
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

    for (const auto& e : enemy)
    {
        DrawCircleV(e.location, e.radius, e.color);
    }

    for (const auto& b : enemy_bullets)
    {
        DrawCircleV(b.location, b.radius, b.color);
    }


    //画自机
    DrawCircleV(player_pos, 12.0f, SKYBLUE);
    DrawCircleV(player_pos, 8.0f, RED);


    for (int i = 0; i < player_bullets.size(); i++)
    {
        DrawCircleV(player_bullets[i].location, player_bullets[i].radius, player_bullets[i].color);
    }
}

void StageScene::OnExit() {
    if (bgTex.width > 0.0f) UnloadTexture(bgTex);
    bgTex = Texture2D{};
}
