#include "Application.h"

#include "utils/utils.h"

bool Application::Init()
{
	_SDL = SDLWindow();
	_SDL.InitSDL();
	
	_window = _SDL.CreateInstance(800u, 600u, "Vulkan");
	
	if (!_window.Window)
	{
		ShowError("Couldn't Initialize Window");
		return false;
	}
	
	_vulkanRenderer = VKRender();
	if (!_vulkanRenderer.InitializeVulkan(&_window))
	{
		ShowError("Couldn't Initialize Vulkan");
		return false;
	}
	
	ShowError("Initialize completed");
	return true;
}

void Application::Run()
{
	bool running = true;

	while (running) {
		_window.Run(
			[&running]() {running = false; },
			[this](Uint32 input) {this->HandleInput(input); }
			);
		_vulkanRenderer.Render();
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
