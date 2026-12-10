#include <iostream>

#include "StageScene.h"
#include "SceneManager.h"
#include "Assets.h"
#include "art_recipes.h"
#include "anim_sprite.h"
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

namespace
{

std::string HudLabel()
{
    static std::string cached;
    if (cached.empty())
    {
        char* text = LoadFileText(Assets::Get().Path("demo_text.txt").c_str());
        if (text != nullptr)
        {
            cached = text;
            const size_t nl = cached.find(char(10));
            if (nl != std::string::npos) cached = cached.substr(0, nl);
            UnloadFileText(text);
        }
        if (cached.empty()) cached = "TOUHOU";
    }
    return cached;
}

} // namespace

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
    p.clear();
    p_score = 0;
    hit_flash_time = 0.0f;
    invincible_time = 0.0f;
    player_hp = 3;

}

void StageScene::Update(float dt)
{
    GT++;

    if (hit_flash_time > 0.0f) hit_flash_time -= dt;
    if (invincible_time > 0.0f) invincible_time -= dt;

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
                P drop;
                drop.location = e.location;
                drop.velocityY = 90.0f;
                drop.radius = 10.0f;
                p.push_back(drop);

                player_bullets.erase(player_bullets.begin() + j);
                enemy.erase(enemy.begin() + i);
                break;
            }
        }
    }

    // 敌人子弹 → 玩家：命中则闪烁 + 短暂无敌 + 扣血
    if (invincible_time <= 0.0f)
    {
        for (int k = (int)enemy_bullets.size() - 1; k >= 0; --k)
        {
            const auto& b = enemy_bullets[k];
            float dx = player_pos.x - b.location.x;
            float dy = player_pos.y - b.location.y;
            float r = player_radius + b.radius;
            if (dx * dx + dy * dy <= r * r)
            {
                enemy_bullets.erase(enemy_bullets.begin() + k);
                hit_flash_time = 0.5f;
                invincible_time = 1.0f;
                --player_hp;
                break;
            }
        }
    }

    for (int k = (int)p.size() - 1; k >= 0; --k)
    {
        P& item = p[k];
        item.location.y += item.velocityY * dt;

        float dx = player_pos.x - item.location.x;
        float dy = player_pos.y - item.location.y;
        float r = player_radius + item.radius + 6.0f;
        if (dx * dx + dy * dy <= r * r)
        {
            ++p_score;
            p.erase(p.begin() + k);
            continue;
        }
        if (item.location.y > GetScreenHeight() + 20.0f)
            p.erase(p.begin() + k);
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

    for (const auto& e : enemy)
    {
        Art::DrawEnemyBody(e.location, e.radius, e.color, (float)GT * 0.016f);
    }

    for (const auto& d : p)
    {
        Art::DrawPowerItem(d.location, d.radius * 1.3f, (float)GT * 0.016f);
    }

    static AnimSprite s_player;
    static bool s_tried = false;

    if (!s_tried)
    {
        s_tried = true;
        if (!LoadAnimSprite(s_player, "..\\resource\\player.png", "..\\resource\\player.json"))
        {
            TraceLog(LOG_WARNING, "player atlas missing, using placeholder");
        }
    }

    const bool flashingRed = hit_flash_time > 0.0f &&((int)(hit_flash_time * 20.0f) % 2 == 0);Color playerTint = WHITE;
    if (flashingRed)              
        playerTint = RED;
    else if (invincible_time > 0.0f) 
        playerTint = Fade(WHITE, 0.55f);

    if (s_player.tex.id != 0)
    {
        DrawAnimSprite(s_player, player_pos, 1.0f, (float)GT * 0.016f, playerTint);
    }
    else
    {
        Art::DrawShipPlaceholder(player_pos, 18.0f, flashingRed ? RED : SKYBLUE);
    }

 
    for (const auto& b : enemy_bullets)
    {
        Art::DrawBulletDiamond(b.location, b.radius * 3.4f, (float)GT * 2.0f, b.color);
    }


    for (int i = 0; i < (int)player_bullets.size(); i++)
    {
        Art::DrawBulletRound(player_bullets[i].location,
                             player_bullets[i].radius + 2.0f,
                             player_bullets[i].color,
                             (float)GT * 0.016f);
    }

    Assets& A = Assets::Get();
    const float panelW = 300.0f;
    const float panelX = (float)GetScreenWidth() - panelW - 24.0f;
    Art::DrawPanel(Rectangle{ panelX, 24.0f, panelW, 96.0f });

    if (A.Title().texture.id != 0)
    {
        const string gt = "GT: " + std::to_string(GT);
        Art::DrawTextBold(A.Title(), gt.c_str(), Vector2{ panelX + 20.0f, 34.0f }, 40.0f, 1.0f, RAYWHITE);

        const string ps = "P: " + std::to_string(p_score);
        Art::DrawTextBold(A.Title(), ps.c_str(), Vector2{ panelX + 20.0f, 78.0f }, 28.0f, 1.0f, GOLD);

        const string label = HudLabel();
        const Vector2 sz = MeasureTextEx(A.Title(), label.c_str(), 44.0f, 2.0f);
        Art::DrawTextBold(A.Title(), label.c_str(),
                          Vector2{ (GetScreenWidth() - sz.x) * 0.5f, 40.0f }, 44.0f, 2.0f,
                          Fade(RAYWHITE, 0.92f));
    }

    for (auto& btn : buttons)
    {
        btn.Draw();
    }

    Art::DrawScanlines(Rectangle{ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() }, 0.04f);
}

void StageScene::OnExit() {
    if (bgTex.width > 0.0f) UnloadTexture(bgTex);
    bgTex = Texture2D{};
}
