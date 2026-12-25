// sk8pc/pace.h - smooth presentation timing (docs/frame_pacing.md).
//
// The console's RealTimeController turns each render frame's dt into a frame + fraction of the recorded sim frames.
// It was built for ~30 fps rendering of 60 Hz ticks: above the tick rate its fraction double counts (it reaches 1
// early and holds), and it follows the main loop's timer, whose wakes are a few ms off the 60 Hz line. Both show as
// uneven motion at PC frame rates. The PC clock instead places the content on the host clock:
//   * the timer thread wakes the main loop on an exact line (PaceTimerWait);
//   * the sim thread reports each stored frame's host time (PaceFrameStored);
//   * the render thread shows content time P(t) = (t - base - Q) / T, where T is the tick period, base the arrival
//     line and Q the delay that keeps the frame being blended in arrived (a high quantile of the arrival jitter plus
//     one tick). Restore target = the newest frame, alpha = P - (newest - 1).
// SK8_PACE_CLOCK=0 restores the console controller, SK8_PRECISE_TIMER=0 the console timer (A/B tests).
// SK8_PACE_LOG=<path>: <path>.render.csv (one line per render frame) and <path>.arrive.csv (one per stored frame).
#ifndef SK8PC_PACE_H
#define SK8PC_PACE_H

namespace sk8pc {

// Whether the PC clock / the precise timer are on (environment, read once).
bool PaceClockEnabled();
bool PacePreciseTimerEnabled();

// Timer thread: waits until the next point of the tick line (period in 100 ns units; may change between calls; a
// tick more than a period late restarts the line). Also publishes the period.
void PaceTimerWait(long long period100ns);

// Timer thread with the console timer (SK8_PRECISE_TIMER=0): publishes the tick period only.
void PaceTickPeriod(long long period100ns);

// The online pace (docs/online/README.md, "Pace"): while this console is in an online game, the main loop's 60 Hz fires
// at 61.5 Hz instead (kOnlinePacePeriod), the Skate 2 port's Online Speed; every tick still simulates 1/60 s. The
// online hub sets it each frame (main thread), the timer thread reads it.
const long long kOnlinePacePeriod = 20000000 / 123;   // 100 ns units: 61.5 Hz
void SetOnlinePace(bool on);
bool OnlinePace();

// Sim thread: the data system stored frame `frame` (DataSysMan::SubmitFrame).
void PaceFrameStored(unsigned int frame);

// Render thread (RealTimeController::Update): the PC clock's restore for this render frame. newest = the last frame
// written (not the invalid frame number). Returns false when the clock has nothing to say (the caller keeps the
// console result).
bool PaceClock(unsigned int newest, unsigned int *frame, float *alpha);

// Render thread: records the restore the controller chose (either clock) when SK8_PACE_LOG is set.
void PaceRecordRestore(float dt, unsigned int newest, unsigned int frame, float alpha, bool pcClock);

} // namespace sk8pc

#endif // SK8PC_PACE_H
