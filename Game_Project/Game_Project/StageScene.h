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

struct Enemy
{
    Vector2 location{};
    Vector2 velocity{};
    float hp = 1.0f;
    float radius = 16.0f;
    float shoot_timer = 0.0f;
    Color color = MAROON;
};

struct enemy_bullet
{
    Vector2 location{};
    Vector2 velocity{};
    float   radius = 3.0f;
    Color   color = ORANGE;
};

struct P
{
    Vector2 location{};
    float   velocityY = 90.0f;
    float   radius = 10.0f;
};

// 通用特效粒子：受击火花 / 死亡爆炸 / 玩家受击，共用一个轻量结构。
// kind: 0=小怪受击火花  1=小怪死亡爆炸  2=玩家受击冲击
struct FxParticle
{
    Vector2 location{};
    float   life = 0.0f;      // 剩余时间
    float   maxLife = 0.3f;   // 总时长
    float   radius = 12.0f;   // 尺寸基准
    Color   color = WHITE;
    int     kind = 0;
};

class StageScene : public Scene
{
private:
    bool m_switch_to_level = false;
    vector<Button> buttons;
    SceneManager* manager;
    string title;

    Vector2 player_pos{};

    deque<player_bullet> player_bullets;

    vector<Enemy> enemy;
    float spawn_time = 0.0f;
    vector<enemy_bullet> enemy_bullets;

    vector<P> p;
    int    p_score = 0;
    float  hit_flash_time = 0.0f;
    float  invincible_time = 0.0f; 
    int    player_hp = 3;
    float  player_radius = 8.0f;

    vector<FxParticle> effects;
    float enemy_max_hp = 3.0f;   // 小怪血量上限

    bool  game_over = false;
    float game_over_time = 0.0f;
    bool  player_dead = false;

    vector<Button> game_over_buttons;
    bool  m_restart_game = false;

    void SpawnEnemy();
    void UpdateEnemies(float dt);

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
