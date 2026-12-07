#include <SDL3/SDL.h>
#include <iostream>
#include "Application.h"

int main() {
    Application app = Application();
    app.Init();
    app.Run();
    app.Terminate();
}
