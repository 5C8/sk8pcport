// re_pc_perf.cpp: per-pass CPU and GPU frame timing (performance work, docs/perf_profile.md).
//
//   RE_PC_PASS_TIMING=<seconds>   every <seconds> print on stderr, averaged over the frames of the interval:
//                                 the render thread's wall time between consecutive PerfMark calls (CPU) and
//                                 the GPU time between the D3D12 timestamps written at the same marks (GPU),
//                                 per mark name; then the CPU time of every thread of the process over the
//                                 interval (busy %, from GetThreadTimes).
//
//   RE_PC_HITCH=<factor>          frame-time hitch log (e.g. 2): every render-thread frame (frame start to the next
//                                 frame start) longer than <factor> x the running median (and 1 ms more) is logged
//                                 with its sections furthest above their running average and the costly events
//                                 counted in it (rhi::Event: pipeline / texture / buffer / view creation, binding
//                                 cache sweeps, GPU waits, Present; file opens per thread; the main thread's sim
//                                 updates). Every RE_PC_HITCH_REPORT seconds (default 10) a summary since
//                                 RE_PC_HITCH_FROM seconds (default 0): frame-time p50 / p90 / p99 / p99.9 / max and
//                                 the count of frames over 2x the median. Printed by the reporter thread.
//
// A mark names the section that follows it, up to the next mark: the marks partition the render thread's
// frame (CPU) and its command stream (GPU). Marks recorded while no command list is open (between EndFrame and
// the next frame) are CPU only. Off (no env var): PerfMark is one predictable branch.

#include "re_pc_core.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <new>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include "rhi/rhi.h"

namespace re_pc {

rhi::Cmd *PerfCurrentCmd();  // re_pc_core.cpp

namespace {

constexpr uint32_t kMaxMarks = 192;  // < rhi::kMaxFrameTimestamps
constexpr uint32_t kRing = 16;

struct FrameRecord
{
    uint64_t serial = 0;  // EndFrame count at this frame's EndFrame (0 = unused)
    uint32_t count = 0;
    bool closed = false;  // the next frame started: every CPU section has its end
    bool gpuOn = false;   // this frame writes GPU timestamps (decided at its start: indices stay contiguous)
    const char *names[kMaxMarks];
    int64_t cpu[kMaxMarks + 1];  // [count] = the next frame's start
    bool gpu[kMaxMarks];         // a timestamp was written at this mark
};

// Per-frame GPU times of a section (malloc: operator new is the game's console-sized heap). The report's median
// column is robust against another process on the GPU, which adds its time to a few sections of a few frames.
template <typename T>
struct MallocAllocator
{
    using value_type = T;
    MallocAllocator() = default;
    template <typename U>
    MallocAllocator(const MallocAllocator<U> &) {}
    T *allocate(size_t n)
    {
        void *q = std::malloc(n * sizeof(T));
        if (q == nullptr)
            throw std::bad_alloc();
        return static_cast<T *>(q);
    }
    void deallocate(T *q, size_t) { std::free(q); }
    template <typename U>
    bool operator==(const MallocAllocator<U> &) const { return true; }
    template <typename U>
    bool operator!=(const MallocAllocator<U> &) const { return false; }
};
using Samples = std::vector<float, MallocAllocator<float>>;

double Median(Samples v)
{
    if (v.empty())
        return 0;
    std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
    return v[v.size() / 2];
}

struct Section
{
    double cpuMs = 0, gpuMs = 0;
    uint32_t cpuFrames = 0, gpuFrames = 0;
    uint32_t order = 0;
    Samples gpuPerFrame;  // this section's GPU ms of each frame read (summed when it occurs several times)
};

struct Perf
{
    bool enabled = false;
    bool gpu = false;        // GPU timestamps (RE_PC_PASS_TIMING_GPU)
    int64_t gpuFrom = 0;     // QPC time the GPU timestamps start
    uint32_t intervalMs = 0;
    DWORD renderThread = 0;
    LARGE_INTEGER frequency{};
    FrameRecord ring[kRing];
    FrameRecord *cur = nullptr;
    uint64_t serial = 0;  // EndFrame calls so far
    bool fine = false;              // RE_PC_PASS_TIMING_FINE: re_pc's own GPU work (resolves, copies) as sections
    const char *section = nullptr;  // the current section
    const char *resume = nullptr;   // the section a fine one interrupted
    // accumulation
    std::unordered_map<const char *, Section> sections;  // by the mark's literal
    uint32_t nextOrder = 0;
    uint32_t frames = 0, gpuFramesRead = 0;
    double gpuBusyMs = 0;
    Samples busyPerFrame;
    int64_t intervalStart = 0;
    uint64_t gpuTicks[rhi::kMaxFrameTimestamps];
    // thread CPU times at the interval start
    std::unordered_map<DWORD, uint64_t> threadTimes;
};

Perf p;

void ThreadReport(double seconds)
{
    typedef HRESULT(WINAPI * GetThreadDescriptionFn)(HANDLE, PWSTR *);
    static GetThreadDescriptionFn getDescription =
        reinterpret_cast<GetThreadDescriptionFn>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetThreadDescription"));
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return;
    struct Row
    {
        DWORD id;
        double busy;
        std::string name;
    };
    std::vector<Row> rows;
    std::unordered_map<DWORD, uint64_t> now;
    THREADENTRY32 te;
    te.dwSize = sizeof(te);
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te))
    {
        if (te.th32OwnerProcessID != GetCurrentProcessId())
            continue;
        HANDLE th = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, te.th32ThreadID);
        if (th == nullptr)
            continue;
        FILETIME c, e, k, u;
        if (GetThreadTimes(th, &c, &e, &k, &u))
        {
            const uint64_t t = ((uint64_t(k.dwHighDateTime) << 32) | k.dwLowDateTime) + ((uint64_t(u.dwHighDateTime) << 32) | u.dwLowDateTime);
            now[te.th32ThreadID] = t;
            auto it = p.threadTimes.find(te.th32ThreadID);
            const uint64_t before = it != p.threadTimes.end() ? it->second : 0;
            const double busy = double(t - before) / 1e7 / seconds;  // 100 ns units
            if (busy >= 0.02 && it != p.threadTimes.end())
            {
                std::string name;
                PWSTR w = nullptr;
                if (getDescription != nullptr && SUCCEEDED(getDescription(th, &w)) && w != nullptr)
                {
                    for (const wchar_t *q = w; *q != 0; ++q)
                        name.push_back(*q < 128 ? char(*q) : '?');
                    LocalFree(w);
                }
                if (te.th32ThreadID == p.renderThread)
                    name += name.empty() ? "render (presents)" : " [render: presents]";
                rows.push_back(Row{te.th32ThreadID, busy, name});
            }
        }
        CloseHandle(th);
    }
    CloseHandle(snap);
    p.threadTimes.swap(now);
    std::sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) { return a.busy > b.busy; });
    std::fprintf(stderr, "re_pc timing: threads (CPU busy over %.1f s, >= 2%%):", seconds);
    for (const Row &r : rows)
        std::fprintf(stderr, " [%lu %s %.0f%%]", static_cast<unsigned long>(r.id), r.name.empty() ? "?" : r.name.c_str(), r.busy * 100.0);
    std::fprintf(stderr, "\n");
}

// One interval's numbers, printed by the reporter thread (printing and the thread census take milliseconds: a
// render-thread stall of that size disturbs the frames being measured).
struct Snapshot
{
    double seconds = 0;
    uint32_t frames = 0, gpuFramesRead = 0;
    double gpuBusyMs = 0;
    Samples busyPerFrame;
    std::vector<std::pair<const char *, Section>> sections;
};

std::mutex g_reportMutex;
std::vector<Snapshot> g_reports;
std::string g_hitchText;  // RE_PC_HITCH lines for the reporter thread
HANDLE g_reportEvent = nullptr;

void Print(const Snapshot &snap)
{
    std::vector<std::pair<const char *, Section>> v = snap.sections;
    std::sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.second.order < b.second.order; });
    double cpuTotal = 0;
    for (const auto &e : v)
        cpuTotal += e.second.cpuMs;
    const double frames = std::max(1u, snap.frames);
    const double gpuFrames = std::max(1u, snap.gpuFramesRead);
    std::fprintf(stderr,
                 "re_pc timing: %.1f s, %u frames, %.1f fps, render thread %.3f ms/frame, GPU busy %.3f ms/frame (%u frames "
                 "read), median %.3f\n",
                 snap.seconds, snap.frames, snap.frames / std::max(snap.seconds, 1e-6), cpuTotal / frames, snap.gpuBusyMs / gpuFrames,
                 snap.gpuFramesRead, Median(snap.busyPerFrame));
    std::fprintf(stderr, "re_pc timing:   %-48s %9s %9s %9s\n", "section", "cpu ms", "gpu ms", "gpu p50");
    for (const auto &e : v)
    {
        const Section &sec = e.second;
        char gpu[32];
        if (sec.gpuFrames != 0)
        {
            // Frames read without the section count as 0 (a section absent from some frames).
            Samples all = sec.gpuPerFrame;
            all.resize(std::max<size_t>(all.size(), snap.gpuFramesRead), 0.0f);
            std::snprintf(gpu, sizeof(gpu), "%9.3f %9.3f", sec.gpuMs / gpuFrames, Median(std::move(all)));
        }
        else
            std::snprintf(gpu, sizeof(gpu), "%9s %9s", "-", "-");
        std::fprintf(stderr, "re_pc timing:   %-48s %9.3f %s\n", e.first, sec.cpuMs / frames, gpu);
    }
    ThreadReport(snap.seconds);
}

DWORD WINAPI ReporterThread(void *)
{
    for (;;)
    {
        WaitForSingleObject(g_reportEvent, INFINITE);
        std::vector<Snapshot> todo;
        std::string hitch;
        {
            std::lock_guard<std::mutex> lock(g_reportMutex);
            todo.swap(g_reports);
            hitch.swap(g_hitchText);
        }
        if (!hitch.empty())
        {
            std::fputs(hitch.c_str(), stderr);
            std::fflush(stderr);
        }
        for (const Snapshot &snap : todo)
            Print(snap);
    }
}

void Report(int64_t now)
{
    Snapshot snap;
    snap.seconds = double(now - p.intervalStart) / double(p.frequency.QuadPart);
    snap.frames = p.frames;
    snap.gpuFramesRead = p.gpuFramesRead;
    snap.gpuBusyMs = p.gpuBusyMs;
    snap.busyPerFrame.swap(p.busyPerFrame);
    snap.sections.assign(p.sections.begin(), p.sections.end());
    {
        std::lock_guard<std::mutex> lock(g_reportMutex);
        g_reports.push_back(std::move(snap));
    }
    SetEvent(g_reportEvent);
    p.sections.clear();
    p.nextOrder = 0;
    p.frames = 0;
    p.gpuFramesRead = 0;
    p.gpuBusyMs = 0;
    p.intervalStart = now;
}

Section &SectionOf(const char *name)
{
    Section &s = p.sections[name];
    if (s.cpuFrames == 0 && s.gpuFrames == 0 && s.order == 0)
        s.order = ++p.nextOrder;
    return s;
}

// A closed frame's CPU sections (all ends known).
void AccumulateCpu(const FrameRecord &f)
{
    for (uint32_t i = 0; i < f.count; ++i)
    {
        Section &s = SectionOf(f.names[i]);
        s.cpuMs += double(f.cpu[i + 1] - f.cpu[i]) * 1000.0 / double(p.frequency.QuadPart);
        ++s.cpuFrames;
    }
    ++p.frames;
}

void CollectGpu(rhi::Device *device)
{
    for (;;)
    {
        uint64_t serial = 0;
        double ticksPerSecond = 0;
        const uint32_t n = device->ReadFrameTimestamps(p.gpuTicks, &serial, &ticksPerSecond);
        if (n == 0 || ticksPerSecond <= 0)
            return;
        const FrameRecord &f = p.ring[serial % kRing];
        if (f.serial != serial)
            continue;  // overwritten
        // GPU sections: from each timestamped mark to the next timestamped one.
        int prev = -1;
        double busy = 0;
        const uint32_t frameIndex = p.gpuFramesRead;
        for (uint32_t i = 0; i < f.count && i < n; ++i)
        {
            if (!f.gpu[i])
                continue;
            if (prev >= 0)
            {
                const double ms = double(int64_t(p.gpuTicks[i] - p.gpuTicks[prev])) * 1000.0 / ticksPerSecond;
                Section &s = SectionOf(f.names[prev]);
                s.gpuMs += ms;
                ++s.gpuFrames;
                // One sample per frame: index = this frame (a repeat in the same frame adds to it).
                if (s.gpuPerFrame.size() <= frameIndex)
                    s.gpuPerFrame.resize(frameIndex + 1, 0.0f);
                s.gpuPerFrame[frameIndex] += static_cast<float>(ms);
                busy += ms;
            }
            prev = static_cast<int>(i);
        }
        p.gpuBusyMs += busy;
        p.busyPerFrame.push_back(static_cast<float>(busy));
        ++p.gpuFramesRead;
    }
}

// ---- hitch log (RE_PC_HITCH) ----------------------------------------------------------------------------

constexpr uint32_t kEvents = uint32_t(rhi::Event::kCount);
const char *const kEventNames[kEvents] = {"pipeline",    "shader",     "texture",     "buffer",      "view",
                                          "view sweep",  "binding evict", "submit wait", "frame wait", "upload page",
                                          "present",     "gpu wait",   "fopen render", "fopen main", "fopen other",
                                          "main update", "user4",      "user5",       "user6",       "user7"};

struct Hitch
{
    bool on = false;
    double factor = 2.0;
    int64_t reportEvery = 0;  // QPC ticks
    int64_t from = 0;         // QPC time the statistics start
    int64_t start = 0, lastReport = 0;
    uint64_t frame = 0;
    rhi::EventTotals last{};
    float window[256] = {};
    uint32_t windowCount = 0, windowPos = 0;
    double median = 0;
    std::vector<float> all;  // frame times (ms) since `from`
    uint64_t over2x = 0, overFactor = 0;
    double maxMs = 0;
    std::unordered_map<const char *, double> sectionAvg;  // running average ms per section
    std::atomic<uint32_t> mainMaxUs{0};                   // the longest main-thread update since the last frame
    std::atomic<DWORD> mainThread{0};
    bool fromSet = false;
    rhi::EventTotals fromTotals{};  // the event totals when the statistics started
};

Hitch h;

void HitchQueue(const std::string &text)
{
    {
        std::lock_guard<std::mutex> lock(g_reportMutex);
        g_hitchText += text;
    }
    SetEvent(g_reportEvent);
}

double Percentile(std::vector<float> &v, double q)
{
    if (v.empty())
        return 0;
    const size_t k = std::min(v.size() - 1, size_t(q * double(v.size() - 1) + 0.5));
    std::nth_element(v.begin(), v.begin() + k, v.end());
    return v[k];
}

void HitchSummary(int64_t now)
{
    std::vector<float> v = h.all;
    const double p50 = Percentile(v, 0.5), p90 = Percentile(v, 0.9), p99 = Percentile(v, 0.99), p999 = Percentile(v, 0.999);
    char line[512];
    std::snprintf(line, sizeof(line),
                  "re_pc hitch summary: %.0f s, %zu frames: p50 %.2f ms, p90 %.2f, p99 %.2f, p99.9 %.2f, max %.2f; "
                  "> 2x median %llu, > %.1fx median + 1 ms %llu\n",
                  double(now - h.start) / double(p.frequency.QuadPart), h.all.size(), p50, p90, p99, p999, h.maxMs,
                  static_cast<unsigned long long>(h.over2x), h.factor, static_cast<unsigned long long>(h.overFactor));
    std::string text = line;
    text += "re_pc hitch summary: events since the start:";
    for (uint32_t e = 0; e < kEvents; ++e)
    {
        const uint64_t n = h.last.count[e] - h.fromTotals.count[e];
        if (n == 0)
            continue;
        std::snprintf(line, sizeof(line), " %s %llu (%.1f ms)", kEventNames[e], static_cast<unsigned long long>(n),
                      double(h.last.ns[e] - h.fromTotals.ns[e]) / 1e6);
        text += line;
    }
    text += "\n";
    HitchQueue(text);
}

// A closed frame: its time against the running median; a slow one is logged with what happened in it.
void HitchFrame(const FrameRecord &f)
{
    const double tick = 1000.0 / double(p.frequency.QuadPart);
    const double ms = double(f.cpu[f.count] - f.cpu[0]) * tick;
    rhi::EventTotals now;
    rhi::ReadEvents(&now);
    const uint32_t mainMaxUs = h.mainMaxUs.exchange(0, std::memory_order_relaxed);
    ++h.frame;
    const int64_t t = f.cpu[f.count];
    const bool counted = t >= h.from;
    const bool primed = h.windowCount >= 64;
    if (counted && !h.fromSet)
    {
        h.fromSet = true;
        h.fromTotals = h.last;
    }
    if (counted)
    {
        h.all.push_back(float(ms));
        h.maxMs = std::max(h.maxMs, ms);
        if (primed && ms > 2.0 * h.median)
            ++h.over2x;
    }
    if (primed && ms > h.median * h.factor && ms > h.median + 1.0)
    {
        if (counted)
            ++h.overFactor;
        std::string text;
        char buf[256];
        std::snprintf(buf, sizeof(buf), "re_pc hitch: %.3f s frame %llu: %.2f ms (median %.2f)", double(t - h.start) * tick / 1000.0,
                      static_cast<unsigned long long>(h.frame), ms, h.median);
        text += buf;
        // The sections furthest above their running average.
        struct Over
        {
            const char *name;
            double ms, over;
        };
        std::vector<Over> over;
        for (uint32_t i = 0; i < f.count; ++i)
        {
            const double sms = double(f.cpu[i + 1] - f.cpu[i]) * tick;
            auto it = h.sectionAvg.find(f.names[i]);
            const double avg = it != h.sectionAvg.end() ? it->second : 0.0;
            if (sms - avg >= 0.3)
                over.push_back(Over{f.names[i], sms, sms - avg});
        }
        std::sort(over.begin(), over.end(), [](const Over &a, const Over &b) { return a.over > b.over; });
        for (size_t i = 0; i < over.size() && i < 5; ++i)
        {
            std::snprintf(buf, sizeof(buf), " | %s %.2f (+%.2f)", over[i].name, over[i].ms, over[i].over);
            text += buf;
        }
        text += " || events:";
        for (uint32_t e = 0; e < kEvents; ++e)
        {
            const uint64_t n = now.count[e] - h.last.count[e];
            const double ems = double(now.ns[e] - h.last.ns[e]) / 1e6;
            // the per-frame waits and Present only when they took a noticeable time
            const bool everyFrame = e >= uint32_t(rhi::Event::kSubmitWait) && e <= uint32_t(rhi::Event::kPresent);
            if (n == 0 || (everyFrame && ems < 0.5) || e == uint32_t(rhi::Event::kUser3))
                continue;
            std::snprintf(buf, sizeof(buf), " %s %llu (%.2f ms)", kEventNames[e], static_cast<unsigned long long>(n), ems);
            text += buf;
        }
        if (mainMaxUs != 0)
        {
            std::snprintf(buf, sizeof(buf), " | main update max %.2f ms", mainMaxUs / 1000.0);
            text += buf;
        }
        text += "\n";
        HitchQueue(text);
    }
    h.last = now;
    // Running section averages (slow frames included: a recurring cost is no news).
    for (uint32_t i = 0; i < f.count; ++i)
    {
        const double sms = double(f.cpu[i + 1] - f.cpu[i]) * tick;
        auto res = h.sectionAvg.emplace(f.names[i], sms);
        if (!res.second)
            res.first->second += (sms - res.first->second) * (1.0 / 64.0);
    }
    // Running median of the last 256 frames, refreshed every 16 frames.
    h.window[h.windowPos] = float(ms);
    h.windowPos = (h.windowPos + 1) % 256;
    h.windowCount = std::min<uint32_t>(h.windowCount + 1, 256);
    if (h.frame % 16 == 0 && h.windowCount >= 16)
    {
        std::vector<float> v(h.window, h.window + h.windowCount);
        h.median = Percentile(v, 0.5);
    }
    if (h.reportEvery > 0 && t - h.lastReport >= h.reportEvery)
    {
        h.lastReport = t;
        HitchSummary(t);
    }
}

void HitchInit()
{
    const char *env = std::getenv("RE_PC_HITCH");
    if (env == nullptr || std::atof(env) <= 0)
        return;
    h.on = true;
    h.factor = std::max(1.1, std::atof(env));
    const char *every = std::getenv("RE_PC_HITCH_REPORT");
    h.reportEvery = int64_t(every != nullptr ? std::atof(every) : 10.0) * p.frequency.QuadPart;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    h.start = h.lastReport = now.QuadPart;
    const char *from = std::getenv("RE_PC_HITCH_FROM");
    h.from = now.QuadPart + int64_t(from != nullptr ? std::atof(from) * double(p.frequency.QuadPart) : 0.0);
    h.all.reserve(1u << 20);
    rhi::SetEventsEnabled(true);
    std::fprintf(stderr, "re_pc: hitch log, frames over %.2fx the running median\n", h.factor);
}

} // namespace

// Now in ns while the hitch log is on, else 0.
unsigned long long HitchClock()
{
    return rhi::EventsEnabled() ? rhi::EventClockNs() : 0;
}

// The main (simulation) thread's update took `ns` (scaffold AppMan::MainLoop; RE_PC_HITCH).
void HitchMainUpdate(uint64_t ns)
{
    if (!rhi::EventsEnabled())
        return;
    rhi::RecordEvent(rhi::Event::kUser3, ns);
    const uint32_t us = uint32_t(std::min<uint64_t>(ns / 1000, 0xFFFFFFFFu));
    uint32_t cur = h.mainMaxUs.load(std::memory_order_relaxed);
    while (us > cur && !h.mainMaxUs.compare_exchange_weak(cur, us, std::memory_order_relaxed))
    {
    }
    if (h.mainThread.load(std::memory_order_relaxed) == 0)
        h.mainThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    // An update longer than the 60 Hz tick delays the simulation (the render thread shows a stale state).
    if (ns > 16666667ull && p.frequency.QuadPart != 0)
    {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        char line[160];
        std::snprintf(line, sizeof(line), "re_pc hitch: %.3f s main thread update %.2f ms\n",
                      double(now.QuadPart - h.start) / double(p.frequency.QuadPart), ns / 1e6);
        HitchQueue(line);
    }
}

// A file open / stat / search took `ns` (the platform file system guard's timing hook; RE_PC_HITCH): counted by the
// thread's kind; one on the render or main thread taking 0.5 ms or more is logged with its path.
void HitchFileOpen(unsigned long long ns, const void *path, bool wide)
{
    if (!rhi::EventsEnabled())
        return;
    const DWORD id = GetCurrentThreadId();
    const bool render = id == p.renderThread, main = id == h.mainThread.load(std::memory_order_relaxed);
    rhi::RecordEvent(render ? rhi::Event::kUser0 : main ? rhi::Event::kUser1 : rhi::Event::kUser2, ns);
    if ((render || main) && ns >= 500000 && path != nullptr)
    {
        char name[300] = {};
        if (wide)
            WideCharToMultiByte(CP_UTF8, 0, static_cast<const wchar_t *>(path), -1, name, sizeof(name) - 1, nullptr, nullptr);
        else
            std::snprintf(name, sizeof(name), "%s", static_cast<const char *>(path));
        char line[400];
        std::snprintf(line, sizeof(line), "re_pc hitch: %s thread file call %.2f ms: %s\n", render ? "render" : "main", ns / 1e6, name);
        HitchQueue(line);
    }
}

bool PerfEnabled()
{
    return p.enabled;
}

void PerfInit()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    const char *env = std::getenv("RE_PC_PASS_TIMING");
    const bool timing = env != nullptr && std::atoi(env) > 0;
    const char *hitchEnv = std::getenv("RE_PC_HITCH");
    const bool hitch = hitchEnv != nullptr && std::atof(hitchEnv) > 0;
    if (!timing && !hitch)
        return;
    // The hitch log alone keeps the marks but prints no interval reports.
    p.intervalMs = timing ? static_cast<uint32_t>(std::atoi(env)) * 1000u : 0xFFFFFFFFu;
    QueryPerformanceFrequency(&p.frequency);
    p.renderThread = GetCurrentThreadId();
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    p.intervalStart = now.QuadPart;
    // RE_PC_PASS_TIMING_GPU=<seconds>: GPU timestamps from that many seconds after the first frame (default 0 with
    // RE_PC_PASS_TIMING, off with the hitch log alone); -1 = CPU only.
    const char *gpuEnv = std::getenv("RE_PC_PASS_TIMING_GPU");
    const int gpuAfter = gpuEnv != nullptr ? std::atoi(gpuEnv) : timing ? 0 : -1;
    p.gpu = gpuAfter >= 0;
    p.gpuFrom = now.QuadPart + int64_t(gpuAfter) * p.frequency.QuadPart;
    p.fine = timing && std::getenv("RE_PC_PASS_TIMING_FINE") != nullptr && std::atoi(std::getenv("RE_PC_PASS_TIMING_FINE")) > 0;
    g_reportEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (HANDLE t = CreateThread(nullptr, 0, ReporterThread, nullptr, 0, nullptr))
        CloseHandle(t);
    p.enabled = true;
    if (timing)
        std::fprintf(stderr, "re_pc: pass timing (CPU + GPU timestamps), report every %u s\n", p.intervalMs / 1000u);
    if (hitch)
        HitchInit();
}

void PerfMarkImpl(const char *name, rhi::Cmd *cmd)
{
    if (GetCurrentThreadId() != p.renderThread || p.cur == nullptr)
        return;
    FrameRecord &f = *p.cur;
    if (f.count >= kMaxMarks)
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const uint32_t i = f.count++;
    f.names[i] = name;
    p.section = name;
    f.cpu[i] = now.QuadPart;
    f.gpu[i] = cmd != nullptr && f.serial == 0 && f.gpuOn && cmd->WriteTimestamp(i);
    // RE_PC_PERF_MARKERS=1: the marks also go into the command list (PIX / DRED context names).
    static const bool markers = std::getenv("RE_PC_PERF_MARKERS") != nullptr;
    if (markers && cmd != nullptr)
        cmd->SetMarker(name);
}

// The command list of a new frame is open: closes the previous record and starts the next one.
void PerfFrameStart(rhi::Cmd *cmd, rhi::Device *device)
{
    if (!p.enabled)
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (p.cur != nullptr)
    {
        p.cur->cpu[p.cur->count] = now.QuadPart;
        p.cur->closed = true;
        AccumulateCpu(*p.cur);
        if (h.on)
            HitchFrame(*p.cur);
    }
    CollectGpu(device);
    if (now.QuadPart - p.intervalStart >= int64_t(p.intervalMs) * p.frequency.QuadPart / 1000)
        Report(now.QuadPart);
    FrameRecord &next = p.ring[(p.serial + 1) % kRing];
    next.serial = 0;
    next.count = 0;
    next.closed = false;
    next.gpuOn = p.gpu && now.QuadPart >= p.gpuFrom;
    p.cur = &next;
    PerfMarkImpl("frame: game render-thread work before RenderMan", cmd);
}

// Before EndFrame: the last GPU mark of the frame. After EndFrame (serial assigned) marks are CPU only.
void PerfBeforeEndFrame(rhi::Cmd *cmd)
{
    if (!p.enabled || p.cur == nullptr)
        return;
    PerfMarkImpl("present: EndFrame (submit, frames-in-flight wait)", cmd);
}

void PerfAfterEndFrame(rhi::Device *device)
{
    if (!p.enabled || p.cur == nullptr)
        return;
    p.serial = device->FrameTimestampSerial();
    p.cur->serial = p.serial;
}

void PerfMark(const char *name)
{
    if (!p.enabled)
        return;
    PerfMarkImpl(name, PerfCurrentCmd());
}

// RE_PC_PASS_TIMING_FINE=1: re_pc's own GPU work inside a caller's section (resolves, copies, depth byte
// conversions) gets a section of its own; PerfFineEnd resumes the caller's section (same name: summed).
void PerfFineBegin(const char *name)
{
    if (!p.fine)
        return;
    const char *resume = p.resume != nullptr ? p.resume : p.section;  // a nested one switches, one End resumes
    PerfMarkImpl(name, PerfCurrentCmd());
    p.resume = resume;
}

void PerfFineEnd()
{
    if (!p.fine || p.resume == nullptr)
        return;
    PerfMarkImpl(p.resume, PerfCurrentCmd());
    p.resume = nullptr;
}

} // namespace re_pc

#else
#include "rhi/rhi.h"
namespace re_pc {
bool PerfEnabled() { return false; }
void PerfInit() {}
void PerfMarkImpl(const char *, rhi::Cmd *) {}
void PerfFrameStart(rhi::Cmd *, rhi::Device *) {}
void PerfBeforeEndFrame(rhi::Cmd *) {}
void PerfAfterEndFrame(rhi::Device *) {}
void PerfMark(const char *) {}
void PerfFineBegin(const char *) {}
void PerfFineEnd() {}
unsigned long long HitchClock() { return 0; }
void HitchMainUpdate(uint64_t) {}
void HitchFileOpen(unsigned long long, const void *, bool) {}
} // namespace re_pc
#endif
