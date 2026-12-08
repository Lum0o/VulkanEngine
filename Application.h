#pragma once
#include "SDLWindow.h"
#include "VKRender.h"

class Application
{
private:
    SDLWindow _SDL;
    WindowInstance _window;

    VKRender _vulkanRenderer;

public:
    bool Init();
    void Run();
    void Terminate();

private:
    void HandleInput(Uint32 input);
};
