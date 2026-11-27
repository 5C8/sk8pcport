// mods/sk8mods/firstrun/skate3_step.cpp - the mods' optional Skate 3 step in the first-run window (skate3_step.h).
#include "sk8mods/firstrun/skate3_step.h"

#if defined(SK8_HAVE_SDL3)
#include "firstrun_ui.h"   // port/firstrun
#include "sk8mods/sk8mods.h"   // SK8MODS_GAME_EXE

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <mutex>
#include <thread>

namespace fs = std::filesystem;
using namespace sk8pc::firstrun_ui;

namespace sk8mods_fr {

namespace {

void (*gLog)(const char*) = nullptr;

void logf(const char* fmt, ...)
{
    char line[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (gLog)
        gLog(line);
}

double now_s()
{
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// Runs the helper with `args` and hands each stdout line to on_line. *proc_out holds the process while it runs
// (for a kill on quit). Returns the exit code (-1: not started, *error set).
int run_helper(const std::vector<std::string>& args, const std::function<void(const std::string&)>& on_line,
               std::mutex* m, SDL_Process** proc_out, std::string* error)
{
    std::vector<const char*> argv;
    for (const std::string& a : args)
        argv.push_back(a.c_str());
    argv.push_back(nullptr);
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void*)argv.data());
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);   // no console window
    SDL_Process* p = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    if (!p)
    {
        if (error)
            *error = std::string("The converter could not be started: ") + SDL_GetError();
        return -1;
    }
    if (m)
    {
        std::lock_guard<std::mutex> g(*m);
        *proc_out = p;
    }
    SDL_IOStream* out = SDL_GetProcessOutput(p);
    std::string buf;
    char tmp[4096];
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
                on_line(line);
            }
            continue;
        }
        if (out && SDL_GetIOStatus(out) == SDL_IO_STATUS_NOT_READY)
        {
            SDL_Delay(20);
            continue;
        }
        break;
    }
    int code = -1;
    SDL_WaitProcess(p, true, &code);
    if (m)
    {
        std::lock_guard<std::mutex> g(*m);
        *proc_out = nullptr;
    }
    SDL_DestroyProcess(p);
    return code;
}

// "OffBoard (Skate 3 walking)" -> "OffBoard"
std::string short_name(const std::string& label)
{
    const size_t p = label.find(" (");
    return p == std::string::npos ? label : label.substr(0, p);
}

std::string name_list(const std::vector<StepInfo>& steps)
{
    std::string s;
    for (size_t i = 0; i < steps.size(); ++i)
    {
        if (i)
            s += i + 1 == steps.size() ? " and " : ", ";
        s += short_name(steps[i].label);
    }
    return s;
}

enum class Phase { Select, Working, Done };

struct Shared
{
    std::mutex m;
    Phase phase = Phase::Select;
    std::string message;           // Select: the error of the last try
    std::string found;             // "Skate 3 Xbox 360 disc image (retail, May 2010): <path>"
    std::string current;           // the step being built
    std::vector<std::string> built;   // "OffBoard (Skate 3 walking)" per step that finished
    SDL_Process* proc = nullptr;
    std::atomic<bool> running{false};
};

void build_job(Shared& sh, const StepEnv& env, std::string source)
{
    sh.running = true;
    struct Done
    {
        Shared& sh;
        ~Done() { sh.running = false; }
    } done{sh};
    {
        std::lock_guard<std::mutex> g(sh.m);
        sh.phase = Phase::Working;
        sh.message.clear();
        sh.found = source;
        sh.current.clear();
        sh.built.clear();
    }
    logf("[sk8mods] skate3 step: source %s\n", source.c_str());
    std::string result, failures, error;
    auto on_line = [&](const std::string& line) {
        logf("[sk8mods] skate3 step: %s\n", line.c_str());
        std::lock_guard<std::mutex> g(sh.m);
        if (line.compare(0, 7, "SKATE3 ") == 0)
        {
            // SKATE3 <disc 0|1>\t<version id>\t<version label>\t<input>
            std::vector<std::string> f;
            size_t a = 7, b;
            while ((b = line.find('\t', a)) != std::string::npos)
            {
                f.push_back(line.substr(a, b - a));
                a = b + 1;
            }
            f.push_back(line.substr(a));
            if (f.size() >= 4)
                sh.found = std::string("Skate 3 Xbox 360 ") + (f[0] == "1" ? "disc image" : "game folder") + " (" + f[2] + "): " + f[3];
        }
        else if (line.compare(0, 7, "RESULT ") == 0)
            result = line.substr(7);
        else
        {
            const size_t c = line.find(": ");
            if (c == std::string::npos || line[0] == ' ')
                return;
            const std::string label = line.substr(0, c), rest = line.substr(c + 2);
            if (rest.compare(0, 8, "building") == 0)
                sh.current = label;
            else if (rest.compare(0, 2, "OK") == 0)
                sh.built.push_back(label);
            else if (rest.compare(0, 7, "FAILED ") == 0)
                failures += (failures.empty() ? "" : " ") + short_name(label) + ": " + rest.substr(7) + ".";
        }
    };
    const int code = run_helper({env.helper, "--skate3", source, "--game", env.exeDir}, on_line, &sh.m, &sh.proc, &error);
    logf("[sk8mods] skate3 step: converter exit code %d: %s\n", code, result.empty() ? "(no result)" : result.c_str());
    std::lock_guard<std::mutex> g(sh.m);
    if (code == 0 && result.compare(0, 2, "OK") == 0)
    {
        sh.phase = Phase::Done;
        return;
    }
    sh.phase = Phase::Select;
    if (!error.empty())
        sh.message = error;
    else if (!failures.empty())
        sh.message = "The mods' data could not be built. " + failures;
    else if (result.compare(0, 7, "FAILED ") == 0)
        sh.message = result.substr(7);
    else
        sh.message = "The converter stopped unexpectedly (exit code " + std::to_string(code) + ").";
}

enum ButtonId { kBtnIso = 1, kBtnFolder, kBtnSkip, kBtnContinue };

} // namespace

std::vector<StepInfo> QuerySteps(const std::string& helper, void (*log)(const char*))
{
    gLog = log;
    std::vector<StepInfo> steps;
    std::error_code ec;
    if (!fs::exists(fs::u8path(helper), ec))
        return steps;
    std::string error;
    const int code = run_helper({helper, "skate3-steps"}, [&](const std::string& line) {
        if (line.compare(0, 5, "STEP ") != 0)
            return;
        const size_t t = line.find('\t', 5);
        if (t != std::string::npos)
            steps.push_back({line.substr(5, t - 5), line.substr(t + 1)});
    }, nullptr, nullptr, &error);
    if (code != 0)
        steps.clear();   // a converter without the mods' data steps
    logf("[sk8mods] skate3 step: %d mod(s) use Skate 3 data%s\n", int(steps.size()), steps.empty() ? " (no step)" : "");
    return steps;
}

bool RunSkate3Step(const StepEnv& env, const std::vector<StepInfo>& steps)
{
    gLog = env.log;
    SDL_Window* win = env.win;
    SDL_Renderer* ren = env.ren;
    Ui ui(win, ren);
    Shared sh;
    DialogResult dlg;
    std::thread worker;
    int focus = 0;
    bool quit = false, finished = false;
    const std::string mods = name_list(steps);
    const std::string data_dir = (fs::u8path(env.exeDir) / "data" / "mods").u8string();

    // TEST ONLY: SK8_TEST_SKATE3=<copy> | skip
    const char* test_env = getenv("SK8_TEST_SKATE3");
    const std::string test = test_env ? test_env : "";
    if (env.test && test.empty())
    {
        logf("[sk8mods] skate3 step: test run without SK8_TEST_SKATE3: skipped\n");
        return true;
    }
    bool test_started = false;
    int shot = 0;
    Phase shot_phase = Phase::Done;
    std::string shot_msg = "-";
    size_t shot_built = 0;
    double test_done_at = 0;
    const double t0 = now_s();
    logf("[sk8mods] skate3 step: offered (%s, %s)\n", mods.c_str(), env.afterImport ? "after the import" : "on its own");

    auto start = [&](const std::string& path) {
        if (worker.joinable())
            worker.join();
        worker = std::thread(build_job, std::ref(sh), std::cref(env), path);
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
                static const SDL_DialogFileFilter filters[] = {{"Skate 3 Xbox 360 disc image (*.iso)", "iso"}, {"All files", "*"}};
                SDL_ShowOpenFileDialog(on_dialog, &dlg, win, filters, 2, nullptr, false);
            }
            else
                SDL_ShowOpenFolderDialog(on_dialog, &dlg, win, nullptr, false);
            break;
        }
        case kBtnSkip:
            logf("[sk8mods] skate3 step: skipped (the mods that need Skate 3 stay off: NEEDS SKATE 3 DATA)\n");
            finished = true;
            break;
        case kBtnContinue:
            finished = true;
            break;
        }
    };

    while (!quit && !finished)
    {
        Phase phase;
        std::string message, found, current;
        std::vector<std::string> built;
        {
            std::lock_guard<std::mutex> g(sh.m);
            phase = sh.phase;
            message = sh.message;
            found = sh.found;
            current = sh.current;
            built = sh.built;
        }
        std::vector<Button> bs;
        const float by = float(kH - 76);
        if (phase == Phase::Select)
        {
            // one row at the bottom: the text above can be long (the version check's messages)
            bs.push_back({kBtnIso, "Disc image (.iso)", {40, by, 310, 48}});
            bs.push_back({kBtnFolder, "Game folder", {366, by, 230, 48}});
            bs.push_back({kBtnSkip, "Skip", {float(kW - 200), by, 160, 48}});
        }
        else if (phase == Phase::Done)
            bs.push_back({kBtnContinue, "Start Skate", {float(kW - 260), by, 220, 48}});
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
                    logf("[sk8mods] skate3 step: file dialog error: %s\n", SDL_GetError());
                if (!dlg.path.empty())
                    start(dlg.path);
            }
        }

        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, 50))
        {
            do
            {
                const int id = handle_event(e, bs, &focus, dialog_open, phase == Phase::Done ? kBtnContinue : 0, &quit);
                if (id)
                    press(id);
            } while (SDL_PollEvent(&e));
        }
        // TEST ONLY
        if (!test.empty())
        {
            if (!test_started && now_s() - t0 > 1.0)
            {
                test_started = true;
                if (test == "skip")
                {
                    logf("[sk8mods] skate3 step: test: Skip\n");
                    press(kBtnSkip);
                }
                else
                    start(test);
            }
            else if (test_started && !sh.running && (phase == Phase::Done || phase == Phase::Select))
            {
                if (test_done_at == 0)
                    test_done_at = now_s();
                else if (now_s() - test_done_at > 2.0)
                {
                    if (phase == Phase::Done)
                        press(kBtnContinue);
                    else
                        quit = true;   // a refused copy: the test ends here
                }
            }
        }

        // ---- draw
        ui.header();
        const float W = float(kW - 80);
        float y = 140;
        switch (phase)
        {
        case Phase::Select:
            if (env.afterImport)
                y = ui.para(40, y, 2, kGood, "Skate is ready.", W) + 6;
            y = ui.para(40, y, 2, kAccent, "Skate 3 (optional): for the " + mods + " mod" + (steps.size() > 1 ? "s" : ""), W) + 6;
            if (message.empty())   // the explanation, or (after a refused copy) the reason in its place
                y = ui.para(40, y, 2, kText,
                            "These mods use animations, camera settings and sounds from Skate 3. To add them, pick your "
                            "Skate 3 for Xbox 360: its disc image or its game folder. Skip to play without them; you can add "
                            "Skate 3 later by starting " SK8MODS_GAME_EXE " --skate3-data.",
                            W);
            else
                y = ui.para(40, y, 2, kError, message, W);
            if (dialog_open)
                ui.text(40, std::min(y + 8, by - 28), 2, kDim, "Waiting for the file dialog...");
            break;
        case Phase::Working: {
            y = ui.para(40, y, 2, kText, current.empty() ? "Checking the Skate 3 files..." : "Building the mods' data...", W);
            y = ui.para(40, y + 4, 2, kDim, found, W);
            for (const std::string& b : built)
                y = ui.para(40, y + 6, 2, kGood, short_name(b) + ": ready", W);
            if (!current.empty())
                ui.para(40, y + 6, 2, kText, short_name(current) + ": building...", W);
            break;
        }
        case Phase::Done:
            y = ui.para(40, y, 2, kGood, "Found " + found, W) + 6;
            for (const std::string& b : built)
                y = ui.para(40, y + 2, 2, kText, b + ": ready", W);
            y = ui.para(40, y + 10, 2, kDim, "Installed in " + data_dir + ". Switch the mods on or off in SETTINGS > MODS.", W);
            break;
        }
        ui.buttons(bs, focus);
        // TEST ONLY: a BMP at each screen change
        if (env.shotsDir && env.shotsDir[0] && (phase != shot_phase || message != shot_msg || built.size() != shot_built))
        {
            shot_phase = phase;
            shot_msg = message;
            shot_built = built.size();
            if (SDL_Surface* s = SDL_RenderReadPixels(ren, nullptr))
            {
                char name[32];
                snprintf(name, sizeof name, "skate3_%02d.bmp", shot++);
                const std::string f = (fs::u8path(env.shotsDir) / name).u8string();
                SDL_SaveBMP(s, f.c_str());
                SDL_DestroySurface(s);
            }
        }
        SDL_RenderPresent(ren);
    }

    if (worker.joinable())
    {
        if (sh.running)
        {
            std::lock_guard<std::mutex> g(sh.m);
            if (sh.proc)
                SDL_KillProcess(sh.proc, true);   // the converter installs only finished folders (rename at the end)
        }
        worker.join();
    }
    for (int i = 0; i < 600; ++i)   // a dialog still open: wait for it (its thread holds the window)
    {
        {
            std::lock_guard<std::mutex> g(dlg.m);
            if (!dlg.open || dlg.done)
                break;
        }
        SDL_PumpEvents();
        SDL_Delay(50);
    }
    return !quit;
}

} // namespace sk8mods_fr

#endif // SK8_HAVE_SDL3
