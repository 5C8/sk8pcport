// Smooth presentation timing: sk8pc/pace.h, docs/frame_pacing.md.
#include "sk8pc/pace.h"

#include "sk8pc/log.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <time.h>
#endif

namespace sk8pc {

namespace {

// ---- host clock -------------------------------------------------------------------------------------------------

int64_t Frequency() {
#ifdef _WIN32
    static const int64_t f = [] {
        LARGE_INTEGER q;
        QueryPerformanceFrequency(&q);
        return static_cast<int64_t>(q.QuadPart);
    }();
    return f;
#else
    return 1000000000;
#endif
}

int64_t Now() {
#ifdef _WIN32
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    return q.QuadPart;
#else
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return int64_t(ts.tv_sec) * 1000000000 + ts.tv_nsec;
#endif
}

double Ms(int64_t ticks) { return double(ticks) * 1000.0 / double(Frequency()); }

bool EnvOn(const char* name) {
    const char* v = std::getenv(name);
    return v == nullptr || *v == 0 || std::strcmp(v, "0") != 0;
}

// ---- shared between threads -------------------------------------------------------------------------------------

std::atomic<int64_t> g_period{0};   // tick period, host ticks (timer thread)

struct Arrival {
    uint32_t frame;
    int64_t time;
};
constexpr uint32_t kRing = 1024;
Arrival g_arrivals[kRing];
std::atomic<uint32_t> g_arrivalCount{0};

// ---- recorder ---------------------------------------------------------------------------------------------------

struct Recorder {
    FILE* render = nullptr;
    FILE* arrive = nullptr;
    int64_t epoch = 0;
    bool init = false;

    void Init() {
        init = true;
        epoch = Now();
        const char* p = std::getenv("SK8_PACE_LOG");
        if (p == nullptr || *p == 0) return;
        const std::string base = p;
        render = std::fopen((base + ".render.csv").c_str(), "w");
        arrive = std::fopen((base + ".arrive.csv").c_str(), "w");
        if (render) {
            std::setvbuf(render, nullptr, _IOFBF, 1 << 20);
            std::fprintf(render, "t_ms,dt_ms,newest,frame,alpha,pc_clock,q_ms\n");
        }
        if (arrive) {
            std::setvbuf(arrive, nullptr, _IOFBF, 1 << 18);
            std::fprintf(arrive, "t_ms,frame\n");
        }
        Logf("[pace] recording to %s.render.csv / .arrive.csv\n", p);
    }
};
Recorder g_rec;
std::atomic<bool> g_recInit{false};
void RecorderInit() {
    // The first caller (render or sim thread) opens the files; the other waits for it.
    static std::atomic<int> state{0};
    int expected = 0;
    if (state.compare_exchange_strong(expected, 1)) {
        g_rec.Init();
        g_recInit.store(true, std::memory_order_release);
    } else {
        while (!g_recInit.load(std::memory_order_acquire)) {
        }
    }
}

// ---- the clock (render thread only) -----------------------------------------------------------------------------

constexpr int kResiduals = 240;   // ~4 s of ticks
constexpr double kQuantile = 0.98;

struct Clock {
    bool anchored = false;
    double T = 0;          // tick period, host ticks
    double base = 0;       // arrival line: frame f is expected at base + f*T (+ jitter)
    double Q = 0;          // applied delay, host ticks
    double r[kResiduals];
    int rCount = 0, rNext = 0;
    uint32_t seen = 0;     // arrivals consumed
    uint32_t lastFrame = 0;
    double lastP = 0;
    int64_t lastNow = 0;
    // stats since the last report
    uint32_t reanchors = 0, lates = 0, behinds = 0;
    double qTarget = 0;

    void Reanchor(uint32_t f, int64_t a) {
        anchored = true;
        base = double(a) - double(f) * T;
        rCount = rNext = 0;
        Q = T + 0.002 * double(Frequency());   // one tick + 2 ms until the jitter is known
        lastP = 0;
        ++reanchors;
    }

    void Push(double v) {
        r[rNext] = v;
        rNext = (rNext + 1) % kResiduals;
        if (rCount < kResiduals) ++rCount;
    }

    double Quantile(double q) const {
        double tmp[kResiduals];
        std::memcpy(tmp, r, sizeof(double) * rCount);
        const int k = std::min(rCount - 1, int(std::ceil(q * rCount)) - 1);
        std::nth_element(tmp, tmp + std::max(0, k), tmp + rCount);
        return tmp[std::max(0, k)];
    }

    void Drain() {
        const uint32_t count = g_arrivalCount.load(std::memory_order_acquire);
        if (count - seen > kRing) seen = count - kRing;   // fell behind the ring: the oldest are gone
        for (; seen != count; ++seen) {
            const Arrival a = g_arrivals[seen % kRing];
            if (!anchored || a.frame != lastFrame + 1) {
                Reanchor(a.frame, a.time);
                lastFrame = a.frame;
                continue;
            }
            lastFrame = a.frame;
            double res = double(a.time) - base - double(a.frame) * T;
            // A stall (loading, a window drag, a breakpoint): the line restarts after it.
            const double med = rCount >= 8 ? Quantile(0.5) : 0.0;
            if (res > med + 2.0 * T) {
                Reanchor(a.frame, a.time);
                continue;
            }
            // Keep the line near the arrivals (the console timer's mean period is not exactly T).
            if (rCount >= kResiduals && std::fabs(med) > 0.25 * T) {
                base += med;
                for (int i = 0; i < rCount; ++i) r[i] -= med;
                Q -= med;   // same content time
                res -= med;
            }
            Push(res);
        }
    }
};
Clock g_clock;

// ---- smoothness report (both clocks) ----------------------------------------------------------------------------

struct Report {
    int64_t start = 0;
    std::vector<float> err;
    uint32_t holds = 0, reversals = 0, frames = 0;
    double lastP = -1;
    int64_t lastT = 0;
    uint32_t lastNewest = 0;

    void Add(int64_t now, uint32_t newest, double P, bool pcClock, double Tticks) {
        if (start == 0) start = now;
        if (lastT != 0 && Tticks > 0 && lastP >= 0) {
            const double expect = double(now - lastT) / Tticks;   // ticks of real time
            const double got = P - lastP;
            if (expect > 0 && expect < 0.5 && newest >= lastNewest && newest - lastNewest < 4) {
                ++frames;
                if (got == 0) ++holds;
                else if (got < 0) ++reversals;
                err.push_back(float(std::fabs(got / expect - 1.0)));
            }
        }
        lastP = P;
        lastT = now;
        lastNewest = newest;
        if (Ms(now - start) >= 10000.0) {
            float p50 = 0, p95 = 0, p99 = 0;
            if (!err.empty()) {
                auto q = [&](double f) {
                    size_t k = std::min(err.size() - 1, size_t(f * double(err.size())));
                    std::nth_element(err.begin(), err.begin() + k, err.end());
                    return err[k] * 100.f;
                };
                p50 = q(0.5);
                p95 = q(0.95);
                p99 = q(0.99);
            }
            Logf("[pace] %s clock: %u frames, step error p50 %.1f%% p95 %.1f%% p99 %.1f%%, holds %u, reversals %u; "
                 "delay %.1f ms (target %.1f), late %u, behind %u, restarts %u\n",
                 pcClock ? "pc" : "console", frames, p50, p95, p99, holds, reversals, pcClock ? Ms(int64_t(g_clock.Q)) : 0.0,
                 pcClock ? Ms(int64_t(g_clock.qTarget)) : 0.0, g_clock.lates, g_clock.behinds, g_clock.reanchors);
            err.clear();
            holds = reversals = frames = 0;
            g_clock.lates = g_clock.behinds = g_clock.reanchors = 0;
            start = now;
        }
    }
};
Report g_report;

} // namespace

bool PaceClockEnabled() {
    static const bool on = EnvOn("SK8_PACE_CLOCK");
    return on;
}

bool PacePreciseTimerEnabled() {
    static const bool on = EnvOn("SK8_PRECISE_TIMER");
    return on;
}

void PaceTimerWait(long long period100ns) {
    const int64_t f = Frequency();
    const int64_t period = int64_t(double(period100ns) * double(f) / 1e7 + 0.5);
    g_period.store(period, std::memory_order_relaxed);
    static int64_t deadline = 0;
    const int64_t now = Now();
    if (deadline == 0 || now - deadline > period)
        deadline = now + period;   // first tick, or a period or more late: restart the line
    else
        deadline += period;
#ifdef _WIN32
    // A high-resolution waitable timer gets within ~0.5 ms, which is enough (the clock measures the arrivals). No
    // spin: the timer thread is pinned to hardware thread 5 (console affinity), and spinning there cost the render
    // thread ~25 % of its frame rate.
    static HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002 /* HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    const int64_t spin = timer != nullptr ? f / 20000 : f * 2 / 1000;
    for (;;) {
        const int64_t left = deadline - Now();
        if (left <= 0) break;
        if (left > spin) {
            const int64_t sleep = left - spin;
            if (timer != nullptr) {
                LARGE_INTEGER due;
                due.QuadPart = -(sleep * 10000000 / f);
                if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
                    WaitForSingleObject(timer, INFINITE);
                    continue;
                }
            }
            Sleep(DWORD(sleep * 1000 / f));
        } else {
            YieldProcessor();
        }
    }
#else
    for (;;) {
        const int64_t left = deadline - Now();
        if (left <= 0) break;
        if (left > 1000000) {
            timespec ts{0, long(left - 500000)};
            nanosleep(&ts, nullptr);
        }
    }
#endif
}

void PaceTickPeriod(long long period100ns) {
    g_period.store(int64_t(double(period100ns) * double(Frequency()) / 1e7 + 0.5), std::memory_order_relaxed);
}

namespace {
std::atomic<bool> g_onlinePace{false};
}

void SetOnlinePace(bool on) {
    if (g_onlinePace.exchange(on, std::memory_order_relaxed) != on)
        Logf("[pace] %s\n", on ? "online pace: the 60 Hz main loop runs at 61.5 Hz" : "online pace off: the main loop at 60 Hz");
}

bool OnlinePace() {
    return g_onlinePace.load(std::memory_order_relaxed);
}

void PaceFrameStored(unsigned int frame) {
    const int64_t t = Now();
    const uint32_t n = g_arrivalCount.load(std::memory_order_relaxed);
    g_arrivals[n % kRing] = Arrival{frame, t};
    g_arrivalCount.store(n + 1, std::memory_order_release);
    if (!g_recInit.load(std::memory_order_acquire)) RecorderInit();
    if (g_rec.arrive) {
        std::fprintf(g_rec.arrive, "%.3f,%u\n", Ms(t - g_rec.epoch), frame);
        if ((n & 127) == 0) std::fflush(g_rec.arrive);   // a test run may be stopped from outside
    }
}

bool PaceClock(unsigned int newest, unsigned int* frame, float* alpha) {
    Clock& c = g_clock;
    const int64_t now = Now();
    const double T = double(g_period.load(std::memory_order_relaxed));
    if (T <= 0) return false;
    if (c.T != 0 && std::fabs(T - c.T) > 0.005 * c.T) c.anchored = false;   // the sim rate changed
    c.T = T;
    c.Drain();
    if (!c.anchored || newest < c.lastFrame - 1 || newest > c.lastFrame + 1) {
        // No arrivals yet, or the data system was reset / is not the stream we watch.
        c.lastNow = now;
        return false;
    }

    // Delay target: the frame blended in must have arrived (r_k + T <= Q) for all but (1 - kQuantile) of frames.
    const double margin = 0.0003 * double(Frequency());
    const double target = (c.rCount >= 16 ? c.Quantile(kQuantile) : 0.002 * double(Frequency())) + T + margin;
    c.qTarget = target;
    const double dt = c.lastNow != 0 ? double(now - c.lastNow) : 0.0;
    c.lastNow = now;
    const double slew = 0.02 * std::min(dt, T);   // content speed stays within 2 %
    if (c.Q < target) c.Q = std::min(target, c.Q + slew);
    else c.Q = std::max(target, c.Q - slew);

    double P = (double(now) - c.base - c.Q) / T;
    const double newestF = double(newest);
    if (P > newestF) {
        // The next frame is late: hold at the newest and take the lateness into the delay (up to a tick), so the
        // content continues from here instead of jumping when the frame comes.
        ++c.lates;
        c.Q += std::min((P - newestF) * T, T);
        P = std::min(newestF, (double(now) - c.base - c.Q) / T);
    }
    if (P < newestF - 3.0) {
        // Far behind (a reanchor with a large first delay): catch up to a frame behind.
        ++c.behinds;
        c.Q = double(now) - c.base - (newestF - 1.0) * T;
        P = newestF - 1.0;
    }
    if (P < c.lastP && c.lastP - P < 4.0) P = c.lastP;   // never backwards
    c.lastP = P;

    // Restore: the frame containing P (the console controller restores up to three frames behind the newest too).
    double fl = std::floor(P);
    unsigned int f = unsigned(fl) + 1;
    float a = float(P - fl);
    if (a <= 0.0f && f > 1) {   // exactly on a frame: that frame at alpha 1
        f -= 1;
        a = 1.0f;
    }
    if (f > newest) {
        f = newest;
        a = 1.0f;
    }
    *frame = f;
    *alpha = a;
    return true;
}

void PaceRecordRestore(float dt, unsigned int newest, unsigned int frame, float alpha, bool pcClock) {
    const int64_t now = Now();
    const double P = double(frame) - 1.0 + double(alpha);
    g_report.Add(now, newest, P, pcClock, double(g_period.load(std::memory_order_relaxed)));
    if (!g_recInit.load(std::memory_order_acquire)) RecorderInit();
    if (g_rec.render)
        std::fprintf(g_rec.render, "%.3f,%.3f,%u,%u,%.4f,%d,%.3f\n", Ms(now - g_rec.epoch), dt * 1000.0, newest, frame,
                     alpha, pcClock ? 1 : 0, pcClock ? Ms(int64_t(g_clock.Q)) : 0.0);
    static int64_t lastFlush = 0;
    if (g_rec.render && Ms(now - lastFlush) > 2000.0) {
        std::fflush(g_rec.render);
        lastFlush = now;
    }
}

} // namespace sk8pc
