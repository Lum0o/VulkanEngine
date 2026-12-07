#pragma once
#include "SDLWindow.h"

class SDLWindow;

class Application
{
private:
    SDLWindow _SDL;
    WindowInstance _window;

public:
    void Init();
    void Run();
    void Terminate();

private:
    void HandleInput(Uint32 input);
};
