#include "Application.h"

void Application::Init()
{
	_SDL = SDLWindow();
	_SDL.InitSDL();

	_vulkanRenderer = VRender();
	_vulkanRenderer.Init();

	_window = _SDL.CreateInstance(800, 600, "Vulkan");
}

void Application::Run()
{
	bool running = true;

	while (running) {
		_window.Run(
			[&running]() {running = false; },
			[this](Uint32 input) {this->HandleInput(input); }
			);
	}
}

void Application::Terminate()
{
	_window.KillWindow();
	_SDL.Terminate();
	_vulkanRenderer.Terminate();
}

void Application::HandleInput(Uint32 input)
{
	std::cout << "[Input] : " << input << "\n";
}
