#include "Application.h"


int main() {
    Application app = Application();
    if (app.Init())
    {
        app.Run();
    }
    app.Terminate();
}
