#include "SceneManager.h"

#include <cstdio>

#include "Bgm.h"

#include <cstdio>

int SceneManager::check() { return sceneDict.size(); }

void SceneManager::RegisterScene(const SceneName& name, Scene* scene)
{
    sceneDict[name] = scene;
}

bool SceneManager::SwitchTo(const SceneName& name)
{
    printf("[SwitchTo] -> %d\n", (int)name);
    fflush(stdout);

    auto findIt = sceneDict.find(name);
    if (findIt == sceneDict.end())
    {
        return false;
    }
    if (currentScene != nullptr)
    {
        currentScene->OnExit();
    }
    currentScene = findIt->second;
    currentScene->OnEnter();
    Bgm::PlayRandom();          // every scene switch picks a new track
    return true;
}

void SceneManager::Update(float dt)
{
    if (currentScene)
        currentScene->Update(dt);
}

void SceneManager::Draw()
{
    if (currentScene)
        currentScene->Draw();
}
