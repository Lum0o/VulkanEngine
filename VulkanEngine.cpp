#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.hpp>   // ou <vulkan/vulkan.hpp> pour les bindings C++
#include <iostream>
#include "Application.h"

int main() {
    Application app = Application();
    app.Init();
    app.Run();
    app.Terminate();
}
