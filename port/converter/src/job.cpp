#include "sk8conv/job.h"

#include <atomic>
#include <condition_variable>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

namespace sk8 {

unsigned default_threads() {
    unsigned n = std::thread::hardware_concurrency();
    return n ? n : 4;
}

void parallel_for(size_t n, unsigned threads, const std::function<void(size_t, unsigned)>& fn) {
    if (threads == 0) threads = default_threads();
    if (threads > n) threads = unsigned(n);
    if (n == 0) return;
    std::atomic<size_t> next{0};
    std::atomic<bool> failed{false};
    std::exception_ptr first;
    std::mutex m;
    auto body = [&](unsigned worker) {
        for (;;) {
            if (failed.load(std::memory_order_relaxed)) return;
            size_t i = next.fetch_add(1);
            if (i >= n) return;
            try {
                fn(i, worker);
            } catch (...) {
                std::lock_guard<std::mutex> g(m);
                if (!first) first = std::current_exception();
                failed = true;
            }
        }
    };
    if (threads <= 1) {
        body(0);
    } else {
        std::vector<std::thread> pool;
        pool.reserve(threads);
        for (unsigned t = 0; t < threads; ++t) pool.emplace_back(body, t);
        for (auto& t : pool) t.join();
    }
    if (first) std::rethrow_exception(first);
}

void ordered_pipeline(size_t n, unsigned threads, size_t window, const std::function<void(size_t, unsigned)>& produce,
                      const std::function<void(size_t)>& consume) {
    if (n == 0) return;
    if (threads == 0) threads = default_threads();
    if (threads > n) threads = unsigned(n);
    if (window < threads) window = threads;
    std::mutex m;
    std::condition_variable cv;
    std::vector<uint8_t> done(n, 0);
    size_t next = 0, consumed = 0;
    bool failed = false;
    std::exception_ptr first;
    auto fail = [&](std::exception_ptr e) {
        std::lock_guard<std::mutex> g(m);
        if (!first) first = e;
        failed = true;
        cv.notify_all();
    };
    auto body = [&](unsigned worker) {
        for (;;) {
            size_t i;
            {
                std::unique_lock<std::mutex> g(m);
                cv.wait(g, [&] { return failed || next >= n || next < consumed + window; });
                if (failed || next >= n) return;
                i = next++;
            }
            try {
                produce(i, worker);
            } catch (...) {
                fail(std::current_exception());
                return;
            }
            std::lock_guard<std::mutex> g(m);
            done[i] = 1;
            cv.notify_all();
        }
    };
    std::vector<std::thread> pool;
    pool.reserve(threads);
    for (unsigned t = 0; t < threads; ++t) pool.emplace_back(body, t);
    for (size_t c = 0; c < n; ++c) {
        {
            std::unique_lock<std::mutex> g(m);
            cv.wait(g, [&] { return failed || done[c]; });
            if (failed) break;
        }
        try {
            consume(c);
        } catch (...) {
            fail(std::current_exception());
            break;
        }
        std::lock_guard<std::mutex> g(m);
        consumed = c + 1;
        cv.notify_all();
    }
    for (auto& t : pool) t.join();
    if (first) std::rethrow_exception(first);
}

struct ProgressReporter::State {
    std::mutex m;
    Progress p;
    ProgressFn fn;
};

ProgressReporter::ProgressReporter(const char* stage, uint64_t total, ProgressFn fn) : s_(new State) {
    s_->p.stage = stage;
    s_->p.total = total;
    s_->fn = std::move(fn);
}

void ProgressReporter::advance(uint64_t amount, const std::string& item) {
    std::lock_guard<std::mutex> g(s_->m);
    s_->p.done += amount;
    if (!s_->fn) return;
    s_->p.item = item;
    s_->fn(s_->p);
}

} // namespace sk8
