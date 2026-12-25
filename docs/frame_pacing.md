# Frame pacing (content clock)

The sim runs fixed 60 Hz ticks on the main thread; the render thread draws between the two newest recorded sim
frames (DataMan::RestoreData(frame, alpha) blends frame-1 and frame). Which point to draw is the time
controller's job (Sk8::RealTimeController).

## Problem (user report 2026-11-23: "the game still feels unsmooth")

- The console controller was made for ~30 fps rendering. Above the tick rate its fraction double counts
  (`min(1, last + accumulated)`): within a tick the content runs ahead, reaches the frame and holds until the next
  tick arrives. Measured in free skate at ~400 fps: **content held on 49-51 % of render frames**, the others moved
  ~2x; step error p50 100 %, p99 ~260 %.
- The 60 Hz timer thread re-armed a relative waitable timer after its own work: sim-frame arrivals a few ms either
  side of the 60 Hz line.

## Fix (port/platform/pace.cpp, sk8pc/pace.h)

- **Content clock** (RealTimeController::Update under SK8_PC): content time P(t) = (t - base - Q) / T. T = tick period
  (from the timer thread), base = the arrival line of the sim frames (host time of each DataSysMan::SubmitFrame),
  Q = 98th percentile of the arrival jitter + one tick + 0.3 ms, slewed at most 2 % of a frame's time. A late frame
  holds at the newest and its lateness goes into Q (at most a tick); a stall (arrival > median + 2 ticks), a sim
  rate change or a gap in frame numbers restarts the line. Restore = the frame containing P; never backwards.
- **Precise timer** (PCExecutionMan::timerThread): wakes on an exact line of TimerPeriod (absolute deadlines on a
  high-resolution waitable timer). No spin: the timer thread is pinned to hardware thread 5 and a 0.6 ms spin cost
  the render thread ~25 % fps. In an online game the 60 Hz line is 61.5 Hz instead (the online pace,
  docs/online/README.md "Pace"); the content clock takes the period from the timer thread and restarts on the change.

Free skate, 2560x1080, uncapped, pushes and turns, 100 s runs (render frame start used as the display time):

| | console | PC clock + precise timer |
|---|---|---|
| render frame time p50 | 2.40 ms | 2.30 ms |
| arrival jitter around the 60 Hz line (p1 / p99) | -26 / +12 ms | -0.5 / +0.8 ms |
| content holds | 51 % | 0 |
| step error p50 / p95 / p99 | 100 / 220 / 270 % | 0.0 / 0.2 / 0.3 % |
| render time - arrival of the restored frame (p50) | 8.3 ms | 9.4 ms |

## Switches

- `SK8_PACE_CLOCK=0`: the console controller. `SK8_PRECISE_TIMER=0`: the console timer.
- `SK8_PACE_LOG=<path>`: `<path>.render.csv` (t, dt, newest, frame, alpha, clock, delay) and `<path>.arrive.csv`.
- The log gets a `[pace]` line every 10 s (either clock): step error p50/p95/p99, holds, reversals, delay, late
  frames, restarts.
