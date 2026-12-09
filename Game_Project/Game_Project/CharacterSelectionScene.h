#pragma once

#include <vector>

#include "Scene.h"
#include "Button.h"

using namespace std;

class SceneManager;

// Minimal character select: three entries, only the first is playable.
class CharacterSelectionScene : public Scene
{
private:
    bool m_switch_to_select = false;
    bool m_switch_to_menu = false;
    vector<Button> buttons;
    SceneManager* manager;

    int   index = 0;            // which character is highlighted
    float lockedFlash = 0.0f;   // > 0 while the "not implemented" hint shows
    float anim = 0.0f;          // drives circle rotation + flicker

    // Portrait sway = a point with mass. The cursor's velocity pushes it, a
    // spring pulls it home, damping bleeds off the energy -> inertia.
    float   swayX = 0.0f;
    float   swayY = 0.0f;
    float   swayVx = 0.0f;
    float   swayVy = 0.0f;
    Vector2 mouseVel{};         // smoothed cursor velocity, px/s
    Vector2 lastMouse{};

    // screenshot helpers
    bool    useMouseOverride = false;
    Vector2 mouseOverride{};
    bool    holdSway = false;   // freeze the physics so a shot keeps its offset

    void Cycle(int delta);

public:
    CharacterSelectionScene(SceneManager* sm);

    void SetIndex(int i) { index = (i + 3) % 3; }
    void SetMouseOverride(Vector2 p) { useMouseOverride = true; mouseOverride = p; }
    void SetSway(float x, float y) { swayX = x; swayY = y; holdSway = true; }

    void OnEnter() override;

    void Update(float dt) override;

    void Draw() override;
};
