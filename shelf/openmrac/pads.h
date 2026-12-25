// OpenMRac's pads: its own code knows keys, mouse buttons and the bare numbers of a joystick, set up on a page made for a keyboard. Here pad one drives car one, and so on; in the menus any pad will do.
#pragma once
#include <SDL2/SDL.h>
#include <algorithm>
struct Pads {
    struct { SDL_GameController* c = nullptr; SDL_JoystickID id = -1; } pad[4];
    float steer[4] = {0, 0, 0, 0};      // 1 all the way left, -1 all the way right (as its cars count)
    int dir = 0; Uint32 next = 0;
    int count() const { int n = 0; for (int i = 0; i != 4; ++i) if (pad[i].c) n = i + 1; return std::max(n, 1); }
    void seen(const SDL_Event& e) {
        if (e.type == SDL_CONTROLLERDEVICEADDED) {
            SDL_GameController* c = SDL_GameControllerOpen(e.cdevice.which); if (!c) return;
            const SDL_JoystickID id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c));
            for (auto& p : pad) if (p.c && p.id == id) { SDL_GameControllerClose(c); return; }
            for (auto& p : pad) if (!p.c) { p.c = c; p.id = id; return; }
            SDL_GameControllerClose(c);
        }
        else if (e.type == SDL_CONTROLLERDEVICEREMOVED) for (auto& p : pad) if (p.c && p.id == e.cdevice.which) { SDL_GameControllerClose(p.c); p.c = nullptr; p.id = -1; }
    }
    int axis(int p, SDL_GameControllerAxis a) const { return pad[p].c ? SDL_GameControllerGetAxis(pad[p].c, a) : 0; }
    bool down(int p, SDL_GameControllerButton b) const { return pad[p].c && SDL_GameControllerGetButton(pad[p].c, b); }
    void drive(unsigned char keys[16]) {      // gas, brake, left, right of each car
        for (int p = 0; p != 4; ++p) {
            const int x = axis(p, SDL_CONTROLLER_AXIS_LEFTX); const bool l = down(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT), r = down(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
            steer[p] = l != r ? (l ? 1.f : -1.f) : std::abs(x) < 5000 ? 0.f : -(x > 0 ? 1.f : -1.f) * std::min(1.f, (std::abs(x) - 5000) / 24000.f);
            keys[p * 4] = down(p, SDL_CONTROLLER_BUTTON_A) || axis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 9000;
            keys[p * 4 + 1] = down(p, SDL_CONTROLLER_BUTTON_B) || down(p, SDL_CONTROLLER_BUTTON_X) || axis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 9000;
            keys[p * 4 + 2] = steer[p] > 0; keys[p * 4 + 3] = steer[p] < 0;
        }
    }
    static int button(const SDL_Event& e, bool menu) {      // the key a button stands for: in a menu, or on the road
        if (e.type != SDL_CONTROLLERBUTTONDOWN) return 0;
        switch (e.cbutton.button) {
        case SDL_CONTROLLER_BUTTON_START: return menu ? SDLK_RETURN : SDLK_ESCAPE;
        case SDL_CONTROLLER_BUTTON_A: return menu ? SDLK_RETURN : 0;
        case SDL_CONTROLLER_BUTTON_B: case SDL_CONTROLLER_BUTTON_BACK: return menu ? SDLK_ESCAPE : 0;
        }
        return 0;
    }
    int arrow() {      // the cross or a stick, held: again and again
        int d = 0;
        for (int p = 0; p != 4; ++p) {
            const int x = axis(p, SDL_CONTROLLER_AXIS_LEFTX), y = axis(p, SDL_CONTROLLER_AXIS_LEFTY);
            if (down(p, SDL_CONTROLLER_BUTTON_DPAD_UP) || (y < -16000 && std::abs(y) > std::abs(x))) d = SDLK_UP;
            else if (down(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || (y > 16000 && std::abs(y) > std::abs(x))) d = SDLK_DOWN;
            else if (down(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || x < -16000) d = SDLK_LEFT;
            else if (down(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || x > 16000) d = SDLK_RIGHT;
        }
        const Uint32 now = SDL_GetTicks();
        if (d != dir) { dir = d; next = now + 400; return d; }
        if (d && now >= next) { next = now + 110; return d; }
        return 0;
    }
};
extern Pads g_pads;
