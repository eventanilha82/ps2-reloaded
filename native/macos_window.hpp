// Main-thread lifecycle of the SDL/Cocoa window; no GS or audio work here.
#pragma once
#ifdef __APPLE__
struct SDL_Window;
namespace ps2::host {
void watch_window(SDL_Window *window);
void unwatch_window();
} // namespace ps2::host
#endif
