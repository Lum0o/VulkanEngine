#pragma once
#include "SDLWindow.h"
#include "VRender.h"

class Application
{
private:
    SDLWindow _SDL;
    WindowInstance _window;

    VRender _vulkanRenderer;

public:
    void Init();
    void Run();
    void Terminate();

private:
    void HandleInput(Uint32 input);
};
