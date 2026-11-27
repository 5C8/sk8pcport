// firstrun.cpp - first-run import of the Xbox 360 or PS3 game data (sk8pc/firstrun.h, docs/first_run_import.md).
//
// Portable C++17: the converter library (port/converter), std::filesystem and SDL3 (window, renderer, file
// dialogs). No OS-specific code here; without SDL3 the import runs headless from --import-source only.
#include "sk8pc/firstrun.h"

#include "sk8conv/import.h"
#include "sk8conv/io.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(SK8_HAVE_SDL3)
#include <SDL3/SDL.h>

#include "firstrun_ui.h"
#endif
#if defined(SK8PC_MOD_DATA_STEP) && defined(SK8_HAVE_SDL3)   // mods: the mods' optional Skate 3 step (mods/sk8mods/firstrun/skate3_step.h)
#include "sk8mods/firstrun/skate3_step.h"
#endif

namespace fs = std::filesystem;

namespace sk8pc {

namespace {

bool gEnabled = false;

// "PlayStation 3 disc image (Europe)" etc. from the helper's SOURCE line (the converter's build names, sk8conv/source.h).
std::string source_kind_text(const std::string& build, bool disc)
{
    const bool ps3 = build.compare(0, 3, "ps3") == 0;
    std::string s = ps3 ? "PlayStation 3" : "Xbox 360";
    s += disc ? " disc image" : " game folder";
    if (build == "ps3-us")
        s += " (USA)";
    else if (build == "ps3-eu")
        s += " (Europe)";
    else if (ps3 && build.size() > 4)
        s += " (" + build.substr(4) + ")";
    else if (build == "retail")
        s += " (retail)";
    else if (build == "dev-2007-10-11")
        s += " (2007-10-11 build)";
    return s;
}
const FirstRunConfig* gConfig = nullptr;


void logf(const char* fmt, ...)
{
    char line[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (gConfig && gConfig->log)
        gConfig->log(line);
}

fs::path u8(const std::string& s) { return fs::u8path(s); }
std::string u8s(const fs::path& p) { return p.u8string(); }

double now_s()
{
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

std::string clock_text(double s)
{
    if (s < 0)
        return "?";
    const long t = long(s + 0.5);
    return t >= 3600 ? sk8::strf("%ld:%02ld:%02ld", t / 3600, t / 60 % 60, t % 60) : sk8::strf("%ld:%02ld", t / 60, t % 60);
}

struct Paths
{
    fs::path exe, data, importing, helper;
};

#if defined(SK8_HAVE_SDL3)

// ---- the import job: a helper process (worker thread)
//
// The conversion runs in `sk8convert import` next to the executable, not in this process: the game's global
// operator new is the console's XAllocator (fixed heaps, not set up before the game starts, not made for
// gigabytes of short-lived blocks on 16+ threads), and every byte the converter allocated here would also stay
// in the game's address space. The helper prints machine-readable lines (cli/src_commands.cpp, import_main);
// a "cancel" line on its stdin, or the end of it when this process goes away, stops it.

enum class Phase { Select, Checking, Converting, Cancelling, Finishing, Done, Failed };

struct Shared
{
    std::mutex m;
    Phase phase = Phase::Select;
    std::string message;               // Select / Failed: the error or note shown
    std::string source_line;           // what is being imported
    sk8::TreeProgress progress;
    bool has_progress = false;
    double started = 0;
    std::atomic<bool> cancel{false};
    std::atomic<bool> running{false};
    bool cancelled = false;            // the last job stopped on Cancel
    SDL_Process* proc = nullptr;       // the helper while it runs (under m)
};

void fail(Shared& sh, const std::string& msg)
{
    logf("[sk8pc] import: FAILED: %s\n", msg.c_str());
    std::lock_guard<std::mutex> g(sh.m);
    sh.phase = Phase::Failed;
    sh.message = msg;
}

void send_cancel(Shared& sh)
{
    sh.cancel = true;
    std::lock_guard<std::mutex> g(sh.m);
    if (sh.phase == Phase::Converting || sh.phase == Phase::Checking)
        sh.phase = Phase::Cancelling;
    if (sh.proc)
        if (SDL_IOStream* in = SDL_GetProcessInput(sh.proc))
        {
            SDL_WriteIO(in, "cancel\n", 7);
            SDL_FlushIO(in);
        }
}

// Moves the finished data.importing to data (the old folder aside first).
bool finish_import(Shared& sh, const Paths& paths)
{
    std::error_code ec;
    std::string why;
    const sk8::PcDataState old = sk8::check_pc_data(u8s(paths.data), &why);
    if (old != sk8::PcDataState::Missing)
    {
        fs::path aside = paths.exe / "data.previous";
        for (int i = 2; fs::exists(aside, ec); ++i)
            aside = paths.exe / sk8::strf("data.previous%d", i);
        fs::rename(paths.data, aside, ec);
        if (ec)
        {
            fail(sh, "Cannot move the old " + u8s(paths.data) + " aside: " + ec.message() + ".");
            return false;
        }
        if (old == sk8::PcDataState::Outdated)   // made by an earlier import: removed (never through a link)
        {
            logf("[sk8pc] import: removing the outdated data (%s)\n", u8s(aside).c_str());
            sk8::safe_remove_tree(u8s(aside));
        }
        else
            logf("[sk8pc] import: the old %s (%s) was kept as %s\n", u8s(paths.data).c_str(), why.c_str(), u8s(aside).c_str());
    }
    else if (fs::exists(paths.data, ec))
        fs::remove(paths.data, ec);   // an empty folder
    fs::rename(paths.importing, paths.data, ec);
    if (ec)
    {
        fail(sh, "Cannot rename " + u8s(paths.importing) + " to " + u8s(paths.data) + ": " + ec.message() + ".");
        return false;
    }
    return true;
}

void import_job(Shared& sh, const Paths& paths, std::string source)
{
    sh.running = true;
    sh.cancel = false;
    {
        std::lock_guard<std::mutex> g(sh.m);
        sh.phase = Phase::Checking;
        sh.message.clear();
        sh.has_progress = false;
        sh.cancelled = false;
        sh.source_line = source;
        sh.started = 0;
    }
    struct Done
    {
        Shared& sh;
        ~Done() { sh.running = false; }
    } done{sh};
    logf("[sk8pc] import: source %s\n", source.c_str());
    std::error_code ec;
    if (!fs::exists(paths.helper, ec))
    {
        fail(sh, "The converter (" + u8s(paths.helper) + ") is missing next to the game. Copy the complete game folder again.");
        return;
    }
    // The PC shader containers are built into the converter (no --pc-shaders: nothing but data\ next to the game).
    const std::string helper = u8s(paths.helper), importing = u8s(paths.importing);
    const char* args[] = {helper.c_str(), "import", source.c_str(), importing.c_str(), nullptr};
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void*)args);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);   // no console window
    SDL_Process* p = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    if (!p)
    {
        fail(sh, std::string("The converter could not be started: ") + SDL_GetError());
        return;
    }
    {
        std::lock_guard<std::mutex> g(sh.m);
        sh.proc = p;
    }
    if (sh.cancel)
        send_cancel(sh);
    SDL_IOStream* out = SDL_GetProcessOutput(p);
    std::string buf, result;
    double last_progress_log = 0;
    char tmp[4096];
    auto handle = [&](const std::string& line) {
        if (line.compare(0, 7, "SOURCE ") == 0)
        {
            // SOURCE <disc 0|1>\t<build>\t<description>
            const size_t t1 = line.find('\t'), t2 = line.find('\t', t1 == std::string::npos ? 0 : t1 + 1);
            const bool disc = line.size() > 7 && line[7] == '1';
            logf("[sk8pc] import: %s\n", t2 == std::string::npos ? line.c_str() : line.c_str() + t2 + 1);
            std::lock_guard<std::mutex> g(sh.m);
            const std::string build = t1 == std::string::npos || t2 == std::string::npos ? std::string() : line.substr(t1 + 1, t2 - t1 - 1);
            sh.source_line = source_kind_text(build, disc) + ": " + source;
            if (sh.phase == Phase::Checking)
                sh.phase = Phase::Converting;
            sh.started = now_s();
        }
        else if (line.compare(0, 9, "PROGRESS ") == 0)
        {
            unsigned long long fd = 0, ft = 0, bd = 0, bt = 0;
            double el = 0, eta = -1;
            char phase[64] = "";
            if (sscanf(line.c_str() + 9, "%llu %llu %llu %llu %lf %lf %63[^\t]", &fd, &ft, &bd, &bt, &el, &eta, phase) >= 6)
            {
                const size_t tab = line.find('\t');
                std::lock_guard<std::mutex> g(sh.m);
                sh.progress.files_done = fd;
                sh.progress.files_total = ft;
                sh.progress.bytes_done = bd;
                sh.progress.bytes_total = bt;
                sh.progress.elapsed_s = el;
                sh.progress.eta_s = eta;
                sh.progress.phase = phase;
                sh.progress.current = tab == std::string::npos ? "" : line.substr(tab + 1);
                sh.has_progress = true;
                if (el - last_progress_log >= 15.0)
                {
                    last_progress_log = el;
                    logf("[sk8pc] import: %s %.1f%% (%llu / %llu files) %s\n", phase, bt ? 100.0 * double(bd) / double(bt) : 0.0, fd, ft,
                         sh.progress.current.c_str());
                }
            }
        }
        else if (line.compare(0, 4, "LOG ") == 0)
            logf("[sk8pc] import: %s\n", line.c_str() + 4);
        else if (line.compare(0, 7, "RESULT ") == 0)
            result = line.substr(7);
    };
    for (;;)
    {
        const size_t n = out ? SDL_ReadIO(out, tmp, sizeof tmp) : 0;
        if (n > 0)
        {
            buf.append(tmp, n);
            size_t nl;
            while ((nl = buf.find('\n')) != std::string::npos)
            {
                std::string line = buf.substr(0, nl);
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                buf.erase(0, nl + 1);
                handle(line);
            }
            continue;
        }
        if (out && SDL_GetIOStatus(out) == SDL_IO_STATUS_NOT_READY)
        {
            SDL_Delay(20);
            continue;
        }
        break;   // end of the output: the helper is done
    }
    int code = -1;
    SDL_WaitProcess(p, true, &code);
    {
        std::lock_guard<std::mutex> g(sh.m);
        sh.proc = nullptr;
    }
    SDL_DestroyProcess(p);
    logf("[sk8pc] import: converter exit code %d: %s\n", code, result.empty() ? "(no result)" : result.c_str());
    if (result.compare(0, 2, "OK") == 0)
    {
        {
            std::lock_guard<std::mutex> g(sh.m);
            sh.phase = Phase::Finishing;
        }
        if (!finish_import(sh, paths))
            return;
        logf("[sk8pc] import: done: %s is ready\n", u8s(paths.data).c_str());
        std::lock_guard<std::mutex> g(sh.m);
        sh.phase = Phase::Done;
        return;
    }
    if (result.compare(0, 9, "CANCELLED") == 0)
    {
        logf("[sk8pc] import: cancelled (the files converted so far are kept: the next import resumes)\n");
        std::lock_guard<std::mutex> g(sh.m);
        sh.phase = Phase::Select;
        sh.cancelled = true;
        sh.message = result.size() > 10 ? result.substr(10) : "Import cancelled.";
        return;
    }
    if (result.compare(0, 7, "FAILED ") == 0)
    {
        fail(sh, result.substr(7));
        return;
    }
    fail(sh, sk8::strf("The converter stopped unexpectedly (exit code %d). Details: %s", code,
                       u8s(paths.importing / ".sk8convert" / "import_report.txt").c_str()));
}

// ---- the window

using namespace firstrun_ui;   // the window's drawing helpers (firstrun_ui.h)

enum ButtonId { kBtnIso = 1, kBtnFolder, kBtnQuit, kBtnCancel, kBtnRetry, kBtnUseOld };

FirstRunResult run_window(const FirstRunConfig& cfg, const Paths& paths, sk8::PcDataState state, const std::string& note)
{
    SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "unaware");   // keep the process as the game expects it
    SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, cfg.activate ? "1" : "0");
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
    {
        logf("[sk8pc] import: no window (SDL video: %s)\n", SDL_GetError());
        return kFirstRunQuit;
    }
    SDL_Window* win = SDL_CreateWindow("Skate", kW, kH, 0);
    SDL_Renderer* ren = win ? SDL_CreateRenderer(win, nullptr) : nullptr;
    if (!win || !ren)
    {
        logf("[sk8pc] import: no window (%s)\n", SDL_GetError());
        if (win)
            SDL_DestroyWindow(win);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return kFirstRunQuit;
    }
    SDL_SetRenderVSync(ren, 1);
    logf("[sk8pc] import: window open (renderer %s)\n", SDL_GetRendererName(ren));
    Ui ui(win, ren);
    Shared sh;
    if (state == sk8::PcDataState::Outdated)
        sh.message = "The game data next to the game was " + note + ". It has to be converted again from the Xbox 360 or PlayStation 3 game.";
    else if (state == sk8::PcDataState::Foreign)
        sh.message = "The data folder next to the game holds no converted game data (" + note + "); it will be kept as data.previous.";
    std::thread worker;
    DialogResult dlg;
    int focus = 0;
    bool quit = false, imported = false;
    const bool test = cfg.source && cfg.source[0];
    if (test)
        worker = std::thread(import_job, std::ref(sh), std::cref(paths), std::string(cfg.source));
    int shot = 0;
    Phase shot_phase = Phase::Done;
    double shot_time = 0, failed_at = 0;
    const double t0 = now_s();

    auto start = [&](const std::string& path) {
        if (worker.joinable())
            worker.join();
        worker = std::thread(import_job, std::ref(sh), std::cref(paths), path);
    };
    auto press = [&](int id) {
        switch (id)
        {
        case kBtnIso:
        case kBtnFolder: {
            std::lock_guard<std::mutex> g(dlg.m);
            if (dlg.open)
                return;
            dlg.open = true;
            dlg.done = false;
            if (id == kBtnIso)
            {
                static const SDL_DialogFileFilter filters[] = {{"Xbox 360 or PlayStation 3 disc image (*.iso, *.cue)", "iso;cue"}, {"All files", "*"}};
                SDL_ShowOpenFileDialog(on_dialog, &dlg, win, filters, 2, nullptr, false);
            }
            else
                SDL_ShowOpenFolderDialog(on_dialog, &dlg, win, nullptr, false);
            break;
        }
        case kBtnQuit:
            quit = true;
            break;
        case kBtnCancel:
            send_cancel(sh);
            break;
        case kBtnRetry: {
            std::lock_guard<std::mutex> g(sh.m);
            sh.phase = Phase::Select;
            break;
        }
        case kBtnUseOld:
            imported = true;   // start with the data as it is
            break;
        }
    };

    // A start with valid data comes here only for the mods' step (--skate3-data): no import then.
    while (!quit && !imported && state != sk8::PcDataState::Valid)
    {
        Phase phase;
        std::string message, source_line;
        sk8::TreeProgress prog;
        bool has_prog;
        double started;
        {
            std::lock_guard<std::mutex> g(sh.m);
            phase = sh.phase;
            message = sh.message;
            source_line = sh.source_line;
            prog = sh.progress;
            has_prog = sh.has_progress;
            started = sh.started;
        }
        if (phase == Phase::Done)
        {
            imported = true;
            break;
        }
        // buttons of this screen
        std::vector<Button> bs;
        const float by = float(kH - 76);
        if (phase == Phase::Select)
        {
            bs.push_back({kBtnIso, "Select disc image (.iso)", {40, 330, 400, 52}});
            bs.push_back({kBtnFolder, "Select game folder", {460, 330, float(kW - 500), 52}});
            if (state == sk8::PcDataState::Outdated)
                bs.push_back({kBtnUseOld, "Start with old data", {40, by, 330, 48}});
            bs.push_back({kBtnQuit, "Quit", {float(kW - 200), by, 160, 48}});
        }
        else if (phase == Phase::Converting || phase == Phase::Checking)
            bs.push_back({kBtnCancel, "Cancel", {float(kW - 200), by, 160, 48}});
        else if (phase == Phase::Failed)
        {
            bs.push_back({kBtnRetry, "Choose again", {40, by, 260, 48}});
            bs.push_back({kBtnQuit, "Quit", {float(kW - 200), by, 160, 48}});
        }
        if (focus >= int(bs.size()))
            focus = 0;
        bool dialog_open;
        {
            std::lock_guard<std::mutex> g(dlg.m);
            dialog_open = dlg.open;
            if (dlg.done)
            {
                dlg.open = dlg.done = false;
                dialog_open = false;
                if (dlg.error)
                    logf("[sk8pc] import: file dialog error: %s\n", SDL_GetError());
                if (!dlg.path.empty())
                    start(dlg.path);
            }
        }

        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, 50))
        {
            do
            {
                switch (e.type)
                {
                case SDL_EVENT_QUIT:
                case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                    if (sh.running)
                        press(kBtnCancel);
                    quit = true;
                    break;
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (e.button.button == SDL_BUTTON_LEFT && !dialog_open)
                        for (const Button& b : bs)
                            if (e.button.x >= b.r.x && e.button.x < b.r.x + b.r.w && e.button.y >= b.r.y && e.button.y < b.r.y + b.r.h)
                                press(b.id);
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (dialog_open || bs.empty())
                        break;
                    if (e.key.key == SDLK_TAB || e.key.key == SDLK_RIGHT || e.key.key == SDLK_DOWN)
                        focus = (focus + 1) % int(bs.size());
                    else if (e.key.key == SDLK_LEFT || e.key.key == SDLK_UP)
                        focus = (focus + int(bs.size()) - 1) % int(bs.size());
                    else if (e.key.key == SDLK_RETURN || e.key.key == SDLK_SPACE || e.key.key == SDLK_KP_ENTER)
                        press(bs[focus].id);
                    else if (e.key.key == SDLK_ESCAPE)
                        press(phase == Phase::Converting || phase == Phase::Checking ? kBtnCancel : kBtnQuit);
                    break;
                default:
                    break;
                }
            } while (SDL_PollEvent(&e));
        }
        // TEST ONLY: Cancel after N seconds of conversion; with --import-source a stop (cancel or failure) quits
        if (test && cfg.cancelAfter > 0 && phase == Phase::Converting && now_s() - started >= cfg.cancelAfter && !sh.cancel)
        {
            logf("[sk8pc] import: test: Cancel after %.0f s\n", double(cfg.cancelAfter));
            press(kBtnCancel);
        }
        if (test && (phase == Phase::Failed || (phase == Phase::Select && !sh.running && now_s() - t0 > 1.0)))
        {
            if (failed_at == 0)
                failed_at = now_s();
            else if (now_s() - failed_at > 2.0)
                quit = true;
        }

        // ---- draw
        ui.header();
        const float W = float(kW - 80);
        float y = 140;
        switch (phase)
        {
        case Phase::Select:
            y = ui.para(40, y, 2, kText, "Skate needs the game files of your Xbox 360 or PlayStation 3 copy of Skate (disc image or folder). They are converted once and "
                                         "stored next to the game:", W);
            y = ui.para(40, y + 4, 2, kDim, u8s(paths.data), W);
            if (!message.empty())
                ui.para(40, y + 14, 2, sh.cancelled ? kAccent : kError, message, W);
            if (dialog_open)
                ui.text(40, 396, 2, kDim, "Waiting for the file dialog...");
            break;
        case Phase::Checking:
            y = ui.para(40, y, 2, kText, "Checking the game files...", W);
            ui.para(40, y + 4, 2, kDim, source_line, W);
            break;
        case Phase::Converting:
        case Phase::Cancelling:
        case Phase::Finishing: {
            ui.text(40, y, 2, kText, phase == Phase::Cancelling ? "Cancelling..." : phase == Phase::Finishing ? "Finishing..." : "Converting the game data");
            y = ui.para(40, y + 26, 2, kDim, source_line, W);
            const double frac = has_prog && prog.bytes_total ? std::min(1.0, double(prog.bytes_done) / double(prog.bytes_total)) : 0.0;
            const float bar_y = std::max(y + 18, 236.f);
            ui.rect({40, bar_y, W, 30}, kPanel);
            ui.rect({40, bar_y, float(W * frac), 30}, kAccent);
            const std::string pct = sk8::strf("%.0f%%", frac * 100.0);
            ui.text(40 + W - float(pct.size() * 16) - 10, bar_y + 7, 2, frac > 0.93 ? kBg : kText, pct);
            float ly = bar_y + 44;
            std::string phase_name = has_prog && !prog.phase.empty() ? prog.phase : "scanning";
            phase_name[0] = char(toupper((unsigned char)phase_name[0]));
            if (!has_prog || prog.files_total == 0)
                ui.text(40, ly, 2, kText, "Reading the game files...");
            else
                ui.text(40, ly, 2, kText,
                        sk8::strf("%s   %llu / %llu files   %.1f / %.1f GB", phase_name.c_str(), (unsigned long long)prog.files_done,
                                  (unsigned long long)prog.files_total, double(prog.bytes_done) / 1073741824.0,
                                  double(prog.bytes_total) / 1073741824.0));
            ly += 26;
            const double el = started > 0 ? now_s() - started : 0;
            ui.text(40, ly, 2, kText,
                    "Elapsed " + clock_text(el) + "   Remaining " + (has_prog && prog.eta_s >= 0 ? "about " + clock_text(prog.eta_s) : "?"));
            ly += 26;
            std::string cur = has_prog ? prog.current : "";
            const size_t cols = size_t(W / 16);
            if (cur.size() > cols)
                cur = "..." + cur.substr(cur.size() - cols + 3);
            ui.text(40, ly, 2, kDim, cur);
            break;
        }
        case Phase::Failed:
            y = ui.para(40, y, 2, kError, "The game data could not be imported.", W);
            y = ui.para(40, y + 6, 2, kText, message, W);
            break;
        case Phase::Done:
            break;
        }
        ui.buttons(bs, focus);
        // TEST ONLY: screenshots at each step and every 20 s of conversion
        if (cfg.shotsDir && cfg.shotsDir[0] && (phase != shot_phase || now_s() - shot_time > 20.0))
        {
            shot_phase = phase;
            shot_time = now_s();
            if (SDL_Surface* s = SDL_RenderReadPixels(ren, nullptr))
            {
                const std::string f = u8s(u8(cfg.shotsDir) / sk8::strf("import_%02d.bmp", shot++));
                SDL_SaveBMP(s, f.c_str());
                SDL_DestroySurface(s);
            }
        }
        SDL_RenderPresent(ren);
    }

    if (worker.joinable())
    {
        if (sh.running)
            send_cancel(sh);
        worker.join();
    }
    // a dialog still open: wait for it (its thread holds the window)
    for (int i = 0; i < 600; ++i)
    {
        {
            std::lock_guard<std::mutex> g(dlg.m);
            if (!dlg.open || dlg.done)
                break;
        }
        SDL_PumpEvents();
        SDL_Delay(50);
    }
#if defined(SK8PC_MOD_DATA_STEP)   // mods: after a finished import (or with --skate3-data) the mods' optional Skate 3 step
    if (!quit && (sh.phase == Phase::Done || state == sk8::PcDataState::Valid))
    {
        const std::vector<sk8mods_fr::StepInfo> steps = sk8mods_fr::QuerySteps(u8s(paths.helper), cfg.log);
        sk8mods_fr::StepEnv env;
        env.win = win;
        env.ren = ren;
        env.exeDir = u8s(paths.exe);
        env.helper = u8s(paths.helper);
        env.afterImport = state != sk8::PcDataState::Valid;
        env.test = test;
        env.shotsDir = cfg.shotsDir;
        env.log = cfg.log;
        if (!steps.empty() && !sk8mods_fr::RunSkate3Step(env, steps))
            quit = true, imported = false;
    }
#endif
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    if (imported && state == sk8::PcDataState::Outdated && sh.phase != Phase::Done)
    {
        logf("[sk8pc] import: starting with the old data (%s)\n", note.c_str());
        return kFirstRunNotNeeded;
    }
    if (state == sk8::PcDataState::Valid)
        return quit ? kFirstRunQuit : kFirstRunNotNeeded;
    return imported ? kFirstRunImported : kFirstRunQuit;
}

#endif // SK8_HAVE_SDL3

} // namespace

void EnableFirstRunImport() { gEnabled = true; }
bool FirstRunImportEnabled() { return gEnabled; }

FirstRunResult RunFirstRun(const FirstRunConfig& cfg)
{
    gConfig = &cfg;
    struct Reset
    {
        ~Reset() { gConfig = nullptr; }
    } reset;
    Paths paths;
    paths.exe = u8(cfg.exeDir);
    paths.data = paths.exe / "data";
    paths.importing = paths.exe / "data.importing";
#if defined(_WIN32)
    paths.helper = paths.exe / "sk8convert.exe";
#else
    paths.helper = paths.exe / "sk8convert";
#endif
    std::string note;
    const sk8::PcDataState state = sk8::check_pc_data(u8s(paths.data), &note);
    if (state == sk8::PcDataState::Valid)
    {
        logf("[sk8pc] data: %s (%s)\n", u8s(paths.data).c_str(), note.c_str());
        if (cfg.modDataStep)   // mods: --skate3-data (the mods' Skate 3 step on its own, mods/sk8mods/firstrun)
        {
#if defined(SK8PC_MOD_DATA_STEP) && defined(SK8_HAVE_SDL3)
            return run_window(cfg, paths, state, note);
#else
            logf("[sk8pc] --skate3-data: no mod of this build uses Skate 3 data\n");
#endif
        }
        return kFirstRunNotNeeded;
    }
    logf("[sk8pc] data: %s: %s: first-run import\n", u8s(paths.data).c_str(),
         state == sk8::PcDataState::Missing ? "no game data" : note.c_str());
#if defined(SK8_HAVE_SDL3)
    const FirstRunResult r = run_window(cfg, paths, state, note);
#else
    logf("[sk8pc] import: this build has no window (SDL3): convert the game with sk8convert and start with --data <dir>\n");
    const FirstRunResult r = kFirstRunQuit;
#endif
    return r;
}

} // namespace sk8pc
