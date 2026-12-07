#pragma once
#include <SDL3/SDL.h>
#include <functional>
#include <iostream>

struct WindowInstance
{
	SDL_Window* Window;

	void KillWindow() {
		if (Window == nullptr) return;
		SDL_DestroyWindow(Window);
		Window = nullptr;
	}

	void Run(std::function<void()> OnClose, std::function<void(Uint32)> OnInput) {
		SDL_Event Event;
		while (SDL_PollEvent(&Event)) 
		{
			if (Event.type == SDL_EVENT_QUIT)
			{
				OnClose();
				KillWindow();
			}
			if (Event.type >= SDL_EVENT_KEY_DOWN && Event.type <= SDL_EVENT_KEY_UP) {
				OnInput(Event.type);
			}
		}
	}
};


class SDLWindow 
{
public:

	void InitSDL();
	void Terminate();
	WindowInstance CreateInstance(int width, int height, const char* name);

private:


};