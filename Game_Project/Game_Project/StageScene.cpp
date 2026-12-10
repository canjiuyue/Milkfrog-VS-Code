#include <iostream>

#include "StageScene.h"
#include "SceneManager.h"
#include "Assets.h"
#include "art_recipes.h"
#include "anim_sprite.h"
#include "Options.h"

namespace Art { Font g_heartFont{}; } 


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

    effects.clear();

    game_over = false;
    game_over_time = 0.0f;
    player_dead = false;

    m_restart_game = false;

    game_over_buttons.clear();
    {
        const float bw = 190.0f, bh = 58.0f, gap = 30.0f;
        const float cx = GetScreenWidth() * 0.5f;
        const float cy = GetScreenHeight() * 0.66f;
        game_over_buttons.emplace_back(cx - gap * 0.5f - bw, cy, bw, bh,
            "Again", [this]() { m_restart_game = true; });
        game_over_buttons.emplace_back(cx + gap * 0.5f, cy, bw, bh,
            "Back", [this]() { m_switch_to_level = true; });
    }

    p_score = 0;
    hit_flash_time = 0.0f;
    invincible_time = 0.0f;
    player_hp = 3;

}

void StageScene::Update(float dt)
{
   GT++;

    if (!game_over && player_hp <= 0)
    {
        game_over = true;
        game_over_time = 0.0f;
        for (int n = 0; n < 3; ++n)
        {
            FxParticle boom;
            boom.location = Vector2{ player_pos.x + (float)GetRandomValue(-12, 12),
                                     player_pos.y + (float)GetRandomValue(-12, 12) };
            boom.life = boom.maxLife = 0.7f + n * 0.12f;
            boom.radius = 26.0f;
            boom.color = (n == 1) ? ORANGE : RED;
            boom.kind = 1;                     
            effects.push_back(boom);
        }
    }

    if (game_over)
    {
        game_over_time += dt;

        if (game_over_time > 1.6f && (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)))
            m_switch_to_level = true;
        if (IsKeyPressed(KEY_ESCAPE)) m_switch_to_level = true;
        if (game_over_time > 1.0f)
        {
            for (auto& btn : game_over_buttons) btn.Update();
        }

        for (int i = (int)effects.size() - 1; i >= 0; --i)
        {
            effects[i].life -= dt;
            if (effects[i].life <= 0.0f) effects.erase(effects.begin() + i);
        }

        if (m_restart_game)
        {
            m_restart_game = false;
            SceneName self = SceneName::Level1;
            if (title == "Level 2")      self = SceneName::Level2;
            else if (title == "Level 3") self = SceneName::Level3;
            manager->SwitchTo(self);  
            return;
        }

        if (m_switch_to_level)
        {
            m_switch_to_level = false;
            manager->SwitchTo(SceneName::Level);
            return;
        }
        return;
    }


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
        e.hp = enemy_max_hp;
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
                // 命中：扣血 + 受击火花
                e.hp -= 1.0f;
                FxParticle spark;
                spark.location = e.location;
                spark.life = spark.maxLife = 0.18f;
                spark.radius = e.radius * 1.2f;
                spark.color = WHITE;
                spark.kind = 0;
                effects.push_back(spark);

                player_bullets.erase(player_bullets.begin() + j);

                if (e.hp <= 0.0f)
                {
                    // 死亡：原地爆炸 + 掉落 P 点
                    FxParticle boom;
                    boom.location = e.location;
                    boom.life = boom.maxLife = 0.45f;
                    boom.radius = e.radius;
                    boom.color = e.color;
                    boom.kind = 1;
                    effects.push_back(boom);

                    P drop;
                    drop.location = e.location;
                    drop.velocityY = 90.0f;
                    drop.radius = 10.0f;
                    p.push_back(drop);

                    enemy.erase(enemy.begin() + i);
                }
                break;
            }
        }
    }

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

                // 玩家受击冲击特效
                FxParticle hurt;
                hurt.location = player_pos;
                hurt.life = hurt.maxLife = 0.4f;
                hurt.radius = 22.0f;
                hurt.color = RED;
                hurt.kind = 2;
                effects.push_back(hurt);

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

    // 推进特效寿命
    for (int i = (int)effects.size() - 1; i >= 0; --i)
    {
        effects[i].life -= dt;
        if (effects[i].life <= 0.0f)
            effects.erase(effects.begin() + i);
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

        // 脚底血条：红色长度 = 当前 hp / 上限 × 条宽
        const float barW = e.radius * 2.2f;
        const float barH = 4.0f;
        const Vector2 barPos{ e.location.x - barW * 0.5f, e.location.y + e.radius + 5.0f };
        DrawRectangleRounded(Rectangle{ barPos.x, barPos.y, barW, barH }, 0.4f, 4, Fade(BLACK, 0.65f));
        const float ratio = (enemy_max_hp > 0.0f) ? (e.hp / enemy_max_hp) : 0.0f;
        if (ratio > 0.0f)
            DrawRectangleRounded(Rectangle{ barPos.x, barPos.y, barW * ratio, barH }, 0.4f, 4, RED);
    }

    // 特效：受击火花 / 死亡爆炸 / 玩家受击
    for (const auto& fx : effects)
    {
        const float prog = 1.0f - (fx.life / fx.maxLife);   // 0 → 1
        if (fx.kind == 0)
        {
            // 小怪受击：白色闪光环
            Art::GlowRing(fx.location, fx.radius * (1.0f + prog), WHITE, 1.0f - prog);
        }
        else if (fx.kind == 1)
        {
            // 小怪死亡：现成的爆炸冲击波
            Art::DrawBurst(fx.location, prog, fx.color);
        }
        else if (fx.kind == 2)
        {
            // 玩家受击：红色冲击环 + 光晕
            Art::GlowRing(fx.location, fx.radius * (1.0f + prog * 1.4f), RED, 1.0f - prog);
        }
    }

    for (const auto& d : p)
    {
        Art::DrawPowerItem(d.location, d.radius * 1.3f, (float)GT * 0.016f);
    }

    static bool s_heartTried = false;
    if (!s_heartTried)
    {
        s_heartTried = true;
        const int heartCp = 0x1F5A4;
        Art::g_heartFont = LoadFontEx("C:/Windows/Fonts/seguiemj.ttf", 64, &heartCp, 1);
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

    const bool flashOn = hit_flash_time > 0.0f && ((GT / 4) % 2 == 0);

    Color playerTint = WHITE;
    if (flashOn)
    {
        playerTint = Fade(RED, 0.35f);
    }
    else if (invincible_time > 0.0f)
    {
        playerTint = Fade(WHITE, 0.55f);
    }

    if (!game_over)   // 死亡后玩家消失，只留爆炸特效
    {
        if (s_player.tex.id != 0)
            DrawAnimSprite(s_player, player_pos, 1.0f, (float)GT * 0.016f, playerTint);
        else
            Art::DrawShipPlaceholder(player_pos, 18.0f, flashOn ? RED : SKYBLUE);
        if (hit_flash_time > 0.0f)
        {
            const float k = hit_flash_time / 0.5f;
            Art::Glow(player_pos, 26.0f + 14.0f * (1.0f - k), RED, 0.55f * k);
        }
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
    Art::DrawPanel(Rectangle{ panelX, 24.0f, panelW, 136.0f });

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

    const int kMaxHp = 3;
    for (int i = 0; i < kMaxHp; ++i)
    {
        const Vector2 hp{ panelX + 34.0f + i * 34.0f, 126.0f };
        if (i < player_hp)
            Art::DrawHeart(hp, 11.0f, RED);                       
        else
            Art::DrawHeart(hp, 11.0f, Fade(DARKGRAY, 0.55f)); 
    }

    for (auto& btn : buttons)
    {
        btn.Draw();
    }

    if (game_over)
    {
        const float ft = game_over_time;
        const int W = GetScreenWidth();
        const int H = GetScreenHeight();
        float shade = ft / 0.5f;
        if (shade > 1.0f) shade = 1.0f;
        DrawRectangle(0, 0, W, H, Fade(BLACK, 0.74f * shade));
        DrawRectangle(0, 0, W, H, Fade(MAROON, 0.16f * shade));

        if (ft > 0.55f)
        {
            const float at = ft - 0.55f;
            float pop = at / 0.35f;
            if (pop > 1.0f) pop = 1.0f;
            const float ease = 1.0f - (1.0f - pop) * (1.0f - pop); 
            const float fs = 30.0f + 62.0f * ease;
            const char* over = "GAME OVER";
            const Vector2 ts = MeasureTextEx(A.Title(), over, fs, 2.0f);
            const Vector2 op{ (W - ts.x) * 0.5f, H * 0.30f };
            Art::DrawTextBold(A.Title(), over, Vector2{ op.x + 3, op.y + 3 }, fs, 2.0f, Fade(BLACK, 0.8f * ease));
            Art::DrawTextBold(A.Title(), over, op, fs, 2.0f, Fade(RED, ease));

            if (ft > 0.95f)
            {
                float a = (ft - 0.95f) / 0.4f;
                if (a > 1.0f) a = 1.0f;
                const string scoreLine = "P  " + std::to_string(p_score);
                const Vector2 ss = MeasureTextEx(A.Title(), scoreLine.c_str(), 34.0f, 1.0f);
                Art::DrawTextBold(A.Title(), scoreLine.c_str(),
                    Vector2{ (W - ss.x) * 0.5f, H * 0.52f }, 34.0f, 1.0f, Fade(GOLD, a));

                if (ft > 1.0f)
                {
                    for (auto& btn : game_over_buttons) btn.Draw();
                }
            }
        }
    }


    Art::DrawScanlines(Rectangle{ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() }, 0.04f);
}

void StageScene::OnExit() {
    if (bgTex.width > 0.0f) UnloadTexture(bgTex);
    bgTex = Texture2D{};
}
