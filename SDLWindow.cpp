#include "SDLWindow.h"
#include <iostream>

void SDLWindow::InitSDL()
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << SDL_GetError() << "\n";
        throw;
    }
}

void SDLWindow::Terminate() {
    SDL_Quit();
}

WindowInstance SDLWindow::CreateInstance(int width, int height, const char* name)
{
    WindowInstance windowInstance;

    windowInstance.Window = SDL_CreateWindow(name, width, height, SDL_WINDOW_VULKAN);
    return windowInstance;
    
}