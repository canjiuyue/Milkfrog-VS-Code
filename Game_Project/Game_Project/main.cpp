#include <iostream>

#include <raylib.h>

#include "SceneName.h"
#include "SceneManager.h"
#include "MenuScene.h"
#include "CharacterSelectionScene.h"
#include "LevelScene.h"
#include "LoadScene.h"
#include "OptionsScene.h"
#include "PlaceholderLevelScene.h"
#include "Level_1.h"

using namespace std;

static SceneManager SM;

MenuScene Menu(&SM);
CharacterSelectionScene CharacterSelection(&SM);
LevelScene Level(&SM);
LoadScene Load(&SM);
OptionsScene Options(&SM);
Level_1Scene Level_1(&SM);
PlaceholderLevelScene Level_2(&SM, "Level 2");
PlaceholderLevelScene Level_3(&SM, "Level 3");

int main()
{
    SetTraceLogLevel(LOG_ALL);
    SM.RegisterScene(SceneName::Menu, &Menu);
    SM.RegisterScene(SceneName::CharacterSelection, &CharacterSelection);
    SM.RegisterScene(SceneName::Level, &Level);
    SM.RegisterScene(SceneName::Load, &Load);
    SM.RegisterScene(SceneName::Options, &Options);
    SM.RegisterScene(SceneName::Level_1, &Level_1);
    SM.RegisterScene(SceneName::Level_2, &Level_2);
    SM.RegisterScene(SceneName::Level_3, &Level_3);

    InitWindow(1200, 1200, "Touhou Red Magic Castle");
    SetTargetFPS(60);

    SM.SwitchTo(SceneName::Menu);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        SM.Update(dt);

        BeginDrawing();
        ClearBackground(BLACK);
        SM.Draw();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
