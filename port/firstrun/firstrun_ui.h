// firstrun_ui.h - the drawing helpers of the first-run window (port/firstrun/firstrun.cpp): colours, buttons,
// word-wrapped text with SDL3's debug font, and the file / folder dialog result. Header only; SDL3 builds only.
// Also used by optional steps that run in the same window after the import (the mods' Skate 3 step,
// mods/sk8mods/firstrun/).
#pragma once

#if defined(SK8_HAVE_SDL3)
#include <SDL3/SDL.h>

#include <mutex>
#include <string>
#include <vector>

namespace sk8pc {
namespace firstrun_ui {

const int kW = 880, kH = 500;

struct Rgb
{
    Uint8 r, g, b;
};
const Rgb kBg{21, 23, 28}, kText{236, 238, 242}, kDim{150, 156, 168}, kAccent{232, 163, 61}, kError{240, 98, 88},
    kPanel{34, 37, 45}, kButton{48, 52, 63}, kButtonHot{70, 76, 92}, kGood{120, 200, 120};

struct Button
{
    int id;
    std::string label;
    SDL_FRect r;
};

class Ui
{
public:
    Ui(SDL_Window* w, SDL_Renderer* r) : win_(w), r_(r) {}

    void color(const Rgb& c, Uint8 a = 255) { SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, a); }
    void text(float x, float y, int scale, const Rgb& c, const std::string& s)
    {
        SDL_SetRenderScale(r_, float(scale), float(scale));
        color(c);
        SDL_RenderDebugText(r_, x / scale, y / scale, s.c_str());
        SDL_SetRenderScale(r_, 1, 1);
    }
    // Word-wrapped text; returns the y below it.
    float para(float x, float y, int scale, const Rgb& c, const std::string& s, float width)
    {
        const size_t cols = size_t(width / (SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale));
        std::string line, word;
        auto flush = [&]() {
            text(x, y, scale, c, line);
            y += (SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 4) * scale;
            line.clear();
        };
        for (size_t i = 0; i <= s.size(); ++i)
        {
            const char ch = i < s.size() ? s[i] : ' ';
            if (ch == ' ' || ch == '\n')
            {
                while (word.size() > cols)
                {
                    if (!line.empty())
                        flush();
                    line = word.substr(0, cols);
                    word.erase(0, cols);
                    flush();
                }
                if (!word.empty())
                {
                    if (line.size() + (line.empty() ? 0 : 1) + word.size() > cols)
                        flush();
                    line += (line.empty() ? "" : " ") + word;
                }
                word.clear();
                if (ch == '\n' && i < s.size())
                    flush();
            }
            else
                word += ch;
        }
        if (!line.empty())
            flush();
        return y;
    }
    void rect(const SDL_FRect& f, const Rgb& c)
    {
        color(c);
        SDL_RenderFillRect(r_, &f);
    }
    void header()
    {
        color(kBg);
        SDL_RenderClear(r_);
        text(40, 34, 5, kText, "SKATE");
        text(44, 84, 2, kDim, "Setting up");
        rect({40, 112, float(kW - 80), 3}, kAccent);
    }
    void buttons(const std::vector<Button>& bs, int focus)
    {
        float mx = 0, my = 0;
        SDL_GetMouseState(&mx, &my);
        for (size_t i = 0; i < bs.size(); ++i)
        {
            const Button& b = bs[i];
            const bool hot = mx >= b.r.x && mx < b.r.x + b.r.w && my >= b.r.y && my < b.r.y + b.r.h;
            rect(b.r, hot ? kButtonHot : kButton);
            if (int(i) == focus)
            {
                color(kAccent);
                SDL_RenderRect(r_, &b.r);
            }
            const float tw = float(b.label.size() * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * 2);
            text(b.r.x + (b.r.w - tw) / 2, b.r.y + (b.r.h - 16) / 2, 2, kText, b.label);
        }
    }
    SDL_Renderer* renderer() { return r_; }
    SDL_Window* window() { return win_; }

private:
    SDL_Window* win_;
    SDL_Renderer* r_;
};

// The result of SDL_ShowOpenFileDialog / SDL_ShowOpenFolderDialog (on_dialog is their callback; user = DialogResult*).
struct DialogResult
{
    std::mutex m;
    bool open = false;
    bool done = false;
    bool error = false;
    std::string path;
};

inline void SDLCALL on_dialog(void* user, const char* const* files, int)
{
    DialogResult* d = static_cast<DialogResult*>(user);
    std::lock_guard<std::mutex> g(d->m);
    d->path = files && files[0] ? files[0] : "";
    d->error = !files;
    d->done = true;
}

// Mouse / keyboard handling shared by the screens: returns the id of the pressed button (0: none). `escape` is the
// id Esc presses. Sets *quit on a window close.
inline int handle_event(const SDL_Event& e, const std::vector<Button>& bs, int* focus, bool dialog_open, int escape, bool* quit)
{
    switch (e.type)
    {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        *quit = true;
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e.button.button == SDL_BUTTON_LEFT && !dialog_open)
            for (const Button& b : bs)
                if (e.button.x >= b.r.x && e.button.x < b.r.x + b.r.w && e.button.y >= b.r.y && e.button.y < b.r.y + b.r.h)
                    return b.id;
        break;
    case SDL_EVENT_KEY_DOWN:
        if (dialog_open || bs.empty())
            break;
        if (e.key.key == SDLK_TAB || e.key.key == SDLK_RIGHT || e.key.key == SDLK_DOWN)
            *focus = (*focus + 1) % int(bs.size());
        else if (e.key.key == SDLK_LEFT || e.key.key == SDLK_UP)
            *focus = (*focus + int(bs.size()) - 1) % int(bs.size());
        else if (e.key.key == SDLK_RETURN || e.key.key == SDLK_SPACE || e.key.key == SDLK_KP_ENTER)
            return bs[*focus].id;
        else if (e.key.key == SDLK_ESCAPE)
            return escape;
        break;
    default:
        break;
    }
    return 0;
}

} // namespace firstrun_ui
} // namespace sk8pc

#endif // SK8_HAVE_SDL3
