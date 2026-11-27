// Job driver: runs N independent items on worker threads and reports progress. Callers store
// results by item index, so output never depends on thread scheduling.
#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace sk8 {

struct Progress {
    const char* stage = "";     // e.g. "census", "big-test"
    uint64_t done = 0;          // work units finished (bytes for the data-set walks)
    uint64_t total = 0;
    std::string item;           // the item that just finished
};
// Called from worker threads, but never concurrently (serialised by ProgressReporter).
using ProgressFn = std::function<void(const Progress&)>;

unsigned default_threads();

// Calls fn(i, worker) for i in [0, n) on `threads` workers (0 = default_threads()). Items are
// handed out in index order. The first exception thrown by fn is rethrown after all workers stop.
void parallel_for(size_t n, unsigned threads, const std::function<void(size_t i, unsigned worker)>& fn);

// Ordered pipeline: produce(i, worker) for i in [0, n) on `threads` workers, handed out in index order and
// never more than `window` items ahead of the consumer; consume(i) runs on the calling thread in index order as
// soon as item i is produced, so writing overlaps the work on the next items (instead of a batch barrier). The
// caller keeps results by index (and frees them in consume). The first exception (either side) is rethrown
// after all workers stop.
void ordered_pipeline(size_t n, unsigned threads, size_t window, const std::function<void(size_t i, unsigned worker)>& produce,
                      const std::function<void(size_t i)>& consume);

// Serialised progress reporting for use inside parallel_for bodies.
class ProgressReporter {
public:
    ProgressReporter(const char* stage, uint64_t total, ProgressFn fn);
    void advance(uint64_t amount, const std::string& item);
private:
    struct State;
    std::shared_ptr<State> s_;
};

} // namespace sk8
