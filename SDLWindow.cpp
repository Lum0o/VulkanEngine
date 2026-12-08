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

WindowInstance SDLWindow::CreateInstance(uint32_t width, uint32_t height, const char* name)
{
    WindowInstance windowInstance 
    {
        .width = width,
        .height = height,
    };

    windowInstance.Window = SDL_CreateWindow(name, width, height, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    return windowInstance;
    
}