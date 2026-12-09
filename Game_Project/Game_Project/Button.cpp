#include "Button.h"

#include "Assets.h"

namespace
{

// ---- look --------------------------------------------------------
constexpr float kRoundness  = 0.35f;   // corner radius as a fraction of the short side
constexpr int   kSegments   = 10;      // corner smoothness
constexpr float kFontSize   = 24.0f;   // matches Assets::Ui(), so glyphs stay crisp
constexpr float kHoverScale = 1.06f;
constexpr float kPressScale = 0.97f;

const Color kIdleBg   {  38,  38,  50, 150 };   // semi-transparent
const Color kHoverBg  {  92, 140, 255, 190 };
const Color kPressBg  {  58,  95, 190, 215 };
const Color kBorder   { 255, 255, 255,  55 };

} // namespace

Button::Button(float x, float y, float w, float h, string t, function<void()> callback)
    : rect{ x, y, w, h }, text(t), onClick(callback)
{
}

void Button::Update()
{
    const Vector2 mouse = GetMousePosition();
    isHovered = CheckCollisionPointRec(mouse, rect);

    // arm on press inside ...
    if (isHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        pressed = true;
    }

    // ... fire only if the release also lands inside (drag-out cancels)
    if (pressed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        const bool inside = CheckCollisionPointRec(mouse, rect);
        pressed = false;

        if (inside && onClick)
        {
            onClick();
        }
    }
}

void Button::Draw()
{
    const float scale = pressed ? kPressScale : (isHovered ? kHoverScale : 1.0f);

    // grow / shrink around the centre, so the layout does not shift
    const Rectangle r{
        rect.x + rect.width  * (1.0f - scale) * 0.5f,
        rect.y + rect.height * (1.0f - scale) * 0.5f,
        rect.width  * scale,
        rect.height * scale
    };

    const Color bg = pressed ? kPressBg : (isHovered ? kHoverBg : kIdleBg);

    DrawRectangleRounded(r, kRoundness, kSegments, bg);
    DrawRectangleRoundedLinesEx(r, kRoundness, kSegments, 1.5f, kBorder);

    // label uses whatever font Assets loaded, so it follows the global setting
    Assets&       A  = Assets::Get();
    const Vector2 sz = A.Measure(text.c_str(), kFontSize);

    A.Text(text.c_str(),
           r.x + (r.width  - sz.x) * 0.5f,
           r.y + (r.height - sz.y) * 0.5f,
           kFontSize, RAYWHITE, true);
}
