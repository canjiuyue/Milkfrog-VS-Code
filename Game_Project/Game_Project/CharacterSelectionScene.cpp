#include <cmath>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "CharacterSelectionScene.h"
#include "SceneManager.h"
#include "Assets.h"
#include "art_recipes.h"

using namespace std;

namespace
{

const char* kPortraits[3] = { "chara/reimu_hd.png", "chara/marisa_hd.png", "chara/sakuya_hd.png" };

// per-character theme: base gradient, magic-circle colour
struct Theme { Color top; Color bottom; Color rune; };
const Theme kTheme[3] = {
    { Color{ 120, 22, 34, 255 }, Color{ 18, 6, 10, 255 }, Color{ 255, 120, 130, 255 } },  // Reimu  red
    { Color{ 122, 88, 16, 255 }, Color{ 20, 15, 5, 255 }, Color{ 255, 205, 90, 255 } },   // Marisa yellow
    { Color{ 30, 48, 120, 255 }, Color{ 6, 9, 24, 255 },  Color{ 140, 180, 255, 255 } },  // Sakuya blue
};
const bool  kPlayable[3]  = { true, false, false };

// ---- sway tuning ------------------------------------------------
// push gain: cursor speed (px/s) -> wanted offset (px). 0.045 s means a
// 1200 px/s flick asks for ~54 px, which is exactly the spare margin.
constexpr float kPushGain    = 0.012f;
constexpr float kMouseSmooth = 14.0f;   // 1/s, cursor velocity smoothing
constexpr float kVelClamp    = 4000.0f; // px/s, ignore teleport-sized jumps
constexpr float kSpring      = 15.0f;   // 1/s^2, pull toward the wanted offset
constexpr float kDamp        = 1.875f;    // 1/s, energy bleed (damping ratio ~0.48)
// -----------------------------------------------------------------

// UTF-8 labels from chara_text.txt:
//   0 title, 1..3 names, 4 "unavailable", 5 "not implemented"
const string& Label(int i)
{
    static vector<string> cache;
    if (cache.empty())
    {
        char* text = LoadFileText(Assets::Get().Path("chara_text.txt").c_str());
        if (text != nullptr)
        {
            // walk the buffer by hand: strtok is flagged by SDLCheck and is
            // stateful across calls, which this does not need
            char* p = text;
            while (*p != '\0')
            {
                char* line = p;
                while (*p != '\0' && *p != '\n') ++p;
                if (*p == '\n') { *p = '\0'; ++p; }

                size_t n = strlen(line);
                if (n > 0 && line[n - 1] == '\r') line[n - 1] = '\0';
                cache.push_back(line);
            }
            UnloadFileText(text);
        }
        if (cache.empty()) cache.push_back("");
    }
    static const string empty;
    return (i >= 0 && i < (int)cache.size()) ? cache[i] : empty;
}

} // namespace

CharacterSelectionScene::CharacterSelectionScene(SceneManager* sm) : manager(sm) {}

void CharacterSelectionScene::Cycle(int delta)
{
    index = (index + delta + 3) % 3;
    lockedFlash = 0.0f;
    cout << "character -> " << index << endl;
}

void CharacterSelectionScene::OnEnter()
{
    cout << "Character Selection" << endl;
    buttons.clear();
    lockedFlash = 0.0f;
    swayX = swayY = swayVx = swayVy = 0.0f;
    mouseVel = Vector2{ 0, 0 };
    lastMouse = GetMousePosition();

    const float btnWidth = 300;
    const float btnHeight = 60;
    const float startX = (1200 - btnWidth) / 2;
    const float startY = 940;
    const float gap = 350;

    buttons.emplace_back(startX, startY, btnWidth, btnHeight, "Confirm", [this]()
    {
        if (kPlayable[index]) m_switch_to_select = true;
        else                  lockedFlash = 1.2f;
    });
    buttons.emplace_back(startX - gap, startY, btnWidth, btnHeight, "Last", [this]() { Cycle(-1); });
    buttons.emplace_back(startX + gap, startY, btnWidth, btnHeight, "Next", [this]() { Cycle(+1); });
    buttons.emplace_back(50, 50, 200, 50, "Back", [this]() { m_switch_to_menu = true; });
}

void CharacterSelectionScene::Update(float dt)
{
    if (lockedFlash > 0.0f) lockedFlash -= dt;
    anim += dt;

    for (auto& btn : buttons)
    {
        btn.Update();
    }

    if (IsKeyPressed(KEY_ESCAPE)) m_switch_to_menu = true;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))  Cycle(-1);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) Cycle(+1);

    // ---- portrait sway: cursor VELOCITY is the force, a spring pulls home ----
    const float   W = (float)GetScreenWidth();
    const float   H = (float)GetScreenHeight();
    const Vector2 m = useMouseOverride ? mouseOverride : GetMousePosition();

    const Texture2D portrait = Assets::Get().Tex(kPortraits[index]);
    const float pw = (portrait.id != 0) ? (float)portrait.width  : W;
    const float ph = (portrait.id != 0) ? (float)portrait.height : H;
    const float marginX = ((pw - W) * 0.5f > 0.0f) ? (pw - W) * 0.5f : 0.0f;
    const float marginY = ((ph - H) * 0.5f > 0.0f) ? (ph - H) * 0.5f : 0.0f;

    // smoothed cursor velocity (px/s): one jittery frame must not kick the sway
    const float rawVx = (dt > 0.0001f) ? Art::ClampF((m.x - lastMouse.x) / dt, -kVelClamp, kVelClamp) : 0.0f;
    const float rawVy = (dt > 0.0001f) ? Art::ClampF((m.y - lastMouse.y) / dt, -kVelClamp, kVelClamp) : 0.0f;
    lastMouse = m;

    const float smooth = 1.0f - std::exp(-kMouseSmooth * dt);
    mouseVel.x += (rawVx - mouseVel.x) * smooth;
    mouseVel.y += (rawVy - mouseVel.y) * smooth;

    if (!holdSway)
    {
        // where the cursor's velocity wants to push the picture
        const float wantX = Art::ClampF(mouseVel.x * kPushGain, -marginX, marginX);
        const float wantY = Art::ClampF(mouseVel.y * kPushGain, -marginY, marginY);

        // a = spring pull + damping  -> overshoots once, then settles (inertia)
        const float ax = (wantX - swayX) * kSpring - swayVx * kDamp;
        const float ay = (wantY - swayY) * kSpring - swayVy * kDamp;

        swayVx += ax * dt;
        swayVy += ay * dt;
        swayX  += swayVx * dt;
        swayY  += swayVy * dt;

        // hit the wall: stop dead so energy does not pile up outside the frame
        if (swayX < -marginX) { swayX = -marginX; swayVx = 0.0f; }
        if (swayX >  marginX) { swayX =  marginX; swayVx = 0.0f; }
        if (swayY < -marginY) { swayY = -marginY; swayVy = 0.0f; }
        if (swayY >  marginY) { swayY =  marginY; swayVy = 0.0f; }
    }

    if (m_switch_to_select)
    {
        cout << "Character Confirmed!" << endl;
        manager->SwitchTo(SceneName::Level);
        m_switch_to_select = false;
    }

    if (m_switch_to_menu)
    {
        manager->SwitchTo(SceneName::Menu);
        m_switch_to_menu = false;
    }
}

void CharacterSelectionScene::Draw()
{
    Assets& A = Assets::Get();
    const float W = (float)GetScreenWidth();
    const float H = (float)GetScreenHeight();
    const bool  hasFont = (A.Title().texture.id != 0);

    const Theme& th = kTheme[index];

    // ---- layer 0: character-coloured backdrop ----
    DrawRectangleGradientV(0, 0, (int)W, (int)H, th.top, th.bottom);
    Art::Glow(Vector2{ W * 0.5f, H * 0.46f }, W * 0.52f, th.rune, 0.10f);

    // ---- layer 1: rotating, flickering magic circle (behind the portrait;
    //      her silhouette is transparent, so the circle shows around it) ----
    {
        const float angle   = anim * 18.0f;
        const float flicker = 0.72f + 0.18f * std::sin(anim * 6.3f)
                                    + 0.10f * std::sin(anim * 23.7f);

        Art::DrawMagicCircle(Vector2{ W * 0.5f + swayX * 0.35f, H * 0.44f + swayY * 0.35f },
                             W * 0.40f, angle, 0.55f, th.rune, flicker);
        Art::DrawMagicCircle(Vector2{ W * 0.5f - swayX * 0.20f, H * 0.44f - swayY * 0.20f },
                             W * 0.26f, -angle * 1.6f, 0.35f, th.rune, flicker);
    }

    // ---- layer 2: portrait: full-bleed, oversized so the sway never exposes an edge ----
    const Texture2D tex = A.Tex(kPortraits[index]);
    if (tex.id != 0)
    {
        // pre-baked at 1300 px, so draw 1:1: no runtime scaling, no blur
        const float w = (float)tex.width;
        const float h = (float)tex.height;

        const Rectangle dst{ W * 0.5f - w * 0.5f + swayX, H * 0.5f - h * 0.5f + swayY, w, h };
        const Rectangle src{ 0, 0, (float)tex.width, (float)tex.height };

        DrawTexturePro(tex, src, dst, Vector2{ 0, 0 }, 0.0f, WHITE);
    }
    else
    {
        DrawRectangle(0, 0, (int)W, (int)H, Color{ 26, 26, 34, 255 });
    }

    // ---- locked: dim the whole picture and say why ----
    if (!kPlayable[index])
    {
        DrawRectangle(0, 0, (int)W, (int)H, Fade(BLACK, 0.58f));

        if (hasFont)
        {
            const string& lock = Label(5);
            const Vector2 sz = MeasureTextEx(A.Title(), lock.c_str(), 68.0f, 3.0f);
            Art::DrawTextBold(A.Title(), lock.c_str(),
                              Vector2{ (W - sz.x) * 0.5f, H * 0.40f }, 68.0f, 3.0f,
                              Color{ 255, 130, 130, 255 });
        }
    }

    // ---- scrims so text stays readable over the artwork ----
    DrawRectangleGradientV(0, 0, (int)W, 200, Fade(BLACK, 0.62f), Fade(BLACK, 0.0f));
    DrawRectangleGradientV(0, (int)H - 320, (int)W, 320, Fade(BLACK, 0.0f), Fade(BLACK, 0.78f));

    // ---- title ----
    if (hasFont)
    {
        const string& title = Label(0);
        const Vector2 sz = MeasureTextEx(A.Title(), title.c_str(), 52.0f, 2.0f);
        Art::DrawTextBold(A.Title(), title.c_str(), Vector2{ (W - sz.x) * 0.5f, 72.0f },
                          52.0f, 2.0f, RAYWHITE);
    }

    // ---- name + availability ----
    if (hasFont)
    {
        const string& name = Label(1 + index);
        const Vector2 sz = MeasureTextEx(A.Title(), name.c_str(), 46.0f, 2.0f);
        const Color   col = kPlayable[index] ? RAYWHITE : Color{ 190, 190, 198, 255 };

        Art::DrawTextBold(A.Title(), name.c_str(), Vector2{ (W - sz.x) * 0.5f, H - 330.0f },
                          46.0f, 2.0f, col);

        if (!kPlayable[index])
        {
            const string& hint = Label(4);
            const Vector2 hz = MeasureTextEx(A.Ui(), hint.c_str(), 24.0f, 1.0f);
            DrawTextEx(A.Ui(), hint.c_str(), Vector2{ (W - hz.x) * 0.5f, H - 240.0f },
                       24.0f, 1.0f, Color{ 240, 140, 140, 255 });
        }

        if (lockedFlash > 0.0f)
        {
            const string& warn = Label(5);
            const Vector2 wz = MeasureTextEx(A.Ui(), warn.c_str(), 26.0f, 1.0f);
            DrawTextEx(A.Ui(), warn.c_str(), Vector2{ (W - wz.x) * 0.5f, H - 200.0f },
                       26.0f, 1.0f, Fade(Color{ 255, 90, 90, 255 }, lockedFlash));
        }
    }

    // ---- page dots ----
    for (int i = 0; i < 3; ++i)
    {
        const Vector2 c{ W * 0.5f + (i - 1) * 36.0f, H - 360.0f };
        DrawCircleV(c, 7.0f, (i == index) ? RAYWHITE : Fade(WHITE, 0.30f));
    }

    for (auto& btn : buttons) btn.Draw();
}
