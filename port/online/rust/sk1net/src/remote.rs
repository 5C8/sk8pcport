//! The other players' skaters as their owners' replay frames show them: the Skate 2 PC port's
//! remote skater playout (`skate2-core`, `session/online/remote_skater.rs`). Skate 1's own
//! presentation draws them (`port/online/game/puppets.cpp`); this side picks the moment to show
//! and blends the frames around it.
//!
//! Frames arrive with network jitter; each is shown a little after it arrives. A line through the
//! recent arrivals (each frame's local arrival tick against its tick) gives the sender's pace, and
//! how late the late ones came behind it the playout delay, so the skater moves at an even pace:
//! its sender's (a game that cannot keep 60 ticks a second sends fewer, a game that runs slower
//! than this one shows more a tick). While the delay changes the moment shown moves on at most a
//! hundredth faster or slower than that pace, a tenth when it is far off, never past the newest
//! frame, and a moment between frames (a lost frame's, or a tick without a pose sample) blends the
//! frames around it: a lost or late frame neither stops the skater nor makes it jump, and a
//! stream that stops resumes where it stopped.

use crate::frames::{BONE_LANES, CAMERA_VALUES, HEADER_WORDS, INTERVAL, NetFrame, tick_before};
use std::collections::{BTreeMap, HashMap, VecDeque};
use std::time::{Duration, Instant};

/// Frames kept behind the one shown.
const KEPT_BEHIND: u32 = 120;
/// The most frames kept, the oldest going first: ten seconds of a sender's ticks, past any lag
/// of the moment shown behind the newest (it reaches the newest at once after a hold). Frames
/// stamped far ahead of the sender's ticks are never shown, and would otherwise pile up.
const KEPT_FRAMES: usize = 600;
/// Arrivals the playout follows: three seconds of a sender's frames.
const ARRIVALS: usize = 180;
/// Ticks added to the late arrivals' delay.
const DELAY_MARGIN: f64 = 3.0;
/// The most the late arrivals delay the moment shown; a frame later than this is bridged as a
/// lost one is.
const MAX_DELAY: f64 = 45.0;
/// A target further than this (a stall, a long loss) is reached at once.
const SNAP_TICKS: f64 = 30.0;
/// The sender's pace bounds, in its ticks a local tick.
const MIN_PACE: f64 = 0.75;
const MAX_PACE: f64 = 1.25;
/// Local ticks over which an arrival's weight in the arrival line falls by e: the line follows a
/// sender whose pace changes within a second or two.
const RECENCY_TICKS: f64 = 90.0;
/// Arrivals further than this many ticks from the line weigh less in it, by their distance (a
/// route's spike, or the backlog a hitch of this console's own ticks stamps early), over this
/// many fits again.
const OUTLIER_TICKS: f64 = 2.0;
const REFITS: usize = 3;
/// Within `FAR_TICKS` of its target the moment shown closes `NEAR_GAIN` of the distance a tick, at
/// most `NEAR_RATE` faster or slower than the sender's pace; further off, or while fewer than
/// [`ARRIVALS`] arrivals set the target (a skater just shown, a rebase), `FAR_GAIN`, at most
/// `FAR_RATE`.
const NEAR_GAIN: f64 = 0.03;
const NEAR_RATE: f64 = 0.01;
const FAR_TICKS: f64 = 3.0;
const FAR_GAIN: f64 = 0.1;
const FAR_RATE: f64 = 0.1;
/// Within this many ticks of the newest frame, past the run allowance, the moment shown slows
/// down rather than run into it.
const HEADROOM_TICKS: f64 = 1.0;
/// The newest frames that all arrive later, or all earlier, than the frames before them let them
/// by more than `SHIFT_TICKS`: the sender's ticks stopped against this console's (a travel), or
/// this console's did, and the arrivals before them no longer say when frames come.
const SHIFT_FRAMES: usize = 12;
const SHIFT_TICKS: f64 = 10.0;
/// How far the late arrivals lay behind the median lately is remembered, decaying by this many
/// ticks a tick (8 a minute): a link that spikes every few seconds meets each spike with the delay
/// the one before set, rather than with a hold.
const RESERVE_DECAY: f64 = 8.0 / 3600.0;
/// Ticks without a frame after which a skater no longer shows: its player stopped sending (a
/// load), and comes back with its frames. A shorter hitch leaves the skater where it was.
const STALE_TICKS: u32 = 180;
/// This console's ticks are held (a load, a travel) when the last one passed longer ago than
/// this: frames arriving meanwhile say nothing of when frames come.
const HELD_AFTER: Duration = Duration::from_millis(100);
/// A cosine above which the root's rotations are blended linearly (and normalized).
const SLERP_LINEAR: f32 = 0.9995;

/// Header words 32 to 38: the root rotation quaternion and world position (`Data::root`).
pub const ROOT_WORD: usize = 32;
/// Header word 43, bit 24: `Data::wasteleported` (the bit-field word after `boardSpeed`; the game
/// checks the layout before it sends a frame).
pub const FLAGS_WORD: usize = 43;
pub const TELEPORT_FLAG: u32 = 1 << 24;

struct Playout {
    /// The local tick and the remote tick of each recent arrival, oldest first.
    arrivals: VecDeque<(u32, u32)>,
    /// The newest remote tick arrived, past which the moment shown never runs.
    newest: Option<u32>,
    /// The remote moment shown last and the local tick it was shown at.
    shown: Option<(f64, u32)>,
    /// The sender's ticks a local tick.
    pace: f64,
    /// How far the late arrivals lay behind the median lately, decaying, and the local tick it
    /// was last measured at.
    reserve: f64,
    reserve_at: Option<u32>,
    /// Frames came while this console's ticks were held: the arrivals before no longer say when
    /// frames come, and the next one counted starts afresh.
    forget: bool,
    /// The sender's run spacing, added to the delay: while one run of frames is lost, or late by
    /// the spread of arrivals, the moment shown still lies between the samples around it, and
    /// the skater moves on through the loss rather than stopping at the last sample.
    allowance: u32,
    /// How far behind the newest frame the last moment shown aimed.
    delay: f64,
}

impl Default for Playout {
    fn default() -> Self {
        Self {
            arrivals: VecDeque::new(),
            newest: None,
            shown: None,
            pace: 1.0,
            reserve: 0.0,
            reserve_at: None,
            forget: false,
            allowance: 0,
            delay: 0.0,
        }
    }
}

/// Ticks from `base` to `tick`.
fn ticks_from(tick: u32, base: u32) -> f64 {
    f64::from(i32::try_from(i64::from(tick) - i64::from(base)).unwrap_or(i32::MAX))
}

/// The arrivals as (remote tick, local tick), counted from the oldest's.
fn relative(arrivals: &VecDeque<(u32, u32)>) -> Vec<(f64, f64)> {
    let Some(&(base_local, base_remote)) = arrivals.front() else { return Vec::new() };
    arrivals.iter().map(|&(local, remote)| (ticks_from(remote, base_remote), ticks_from(local, base_local))).collect()
}

/// The arrival line `local = remote * slope + intercept` through `points` (remote, local) by
/// least squares, each point weighted by how recent it is (with `recency`) and, fitted again, by
/// how close it lies to the line before; its slope within the pace bounds.
fn arrival_line(points: &[(f64, f64)], recency: bool) -> Option<(f64, f64)> {
    let newest = points.iter().map(|&(_, local)| local).fold(f64::MIN, f64::max);
    let mut line: Option<(f64, f64)> = None;
    for _ in 0..=REFITS {
        let weights: Vec<f64> = points
            .iter()
            .map(|&(remote, local)| {
                let recent = if recency { ((local - newest) / RECENCY_TICKS).exp() } else { 1.0 };
                let near = line.map_or(1.0, |(slope, intercept)| OUTLIER_TICKS / (local - remote.mul_add(slope, intercept)).abs().max(OUTLIER_TICKS));
                recent * near
            })
            .collect();
        let total: f64 = weights.iter().sum();
        if total <= 0.0 {
            break;
        }
        let weighted = |value: fn(&(f64, f64)) -> f64| points.iter().zip(&weights).map(|(point, weight)| weight * value(point)).sum::<f64>() / total;
        let (mean_remote, mean_local) = (weighted(|point| point.0), weighted(|point| point.1));
        let (spread, covariance) = points.iter().zip(&weights).fold((0.0, 0.0), |(spread, covariance), (&(remote, local), weight)| {
            let along = weight * (remote - mean_remote);
            (along.mul_add(remote - mean_remote, spread), along.mul_add(local - mean_local, covariance))
        });
        if spread <= 0.0 {
            break;
        }
        let slope = (covariance / spread).clamp(MAX_PACE.recip(), MIN_PACE.recip());
        line = Some((slope, slope.mul_add(-mean_remote, mean_local)));
    }
    line
}

/// How far each point lies behind the line, in local ticks, ascending.
fn lateness(points: &[(f64, f64)], (slope, intercept): (f64, f64)) -> Vec<f64> {
    let mut late: Vec<f64> = points.iter().map(|&(remote, local)| local - remote.mul_add(slope, intercept)).collect();
    late.sort_by(f64::total_cmp);
    late
}

/// The value `percent` of the way up `sorted`.
fn percentile(sorted: &[f64], percent: usize) -> f64 {
    sorted[(sorted.len() * percent / 100).min(sorted.len() - 1)]
}

impl Playout {
    fn arrived(&mut self, local: u32, remote: u32) {
        if std::mem::take(&mut self.forget) {
            self.arrivals.clear();
        }
        if self.arrivals.len() == ARRIVALS {
            self.arrivals.pop_front();
        }
        self.arrivals.push_back((local, remote));
        self.newer(remote);
        self.rebase();
    }

    /// A frame that came while this console's ticks were held.
    fn held(&mut self, remote: u32) {
        self.forget = true;
        self.newer(remote);
    }

    fn newer(&mut self, remote: u32) {
        if self.newest.is_none_or(|newest| tick_before(newest, remote)) {
            self.newest = Some(remote);
        }
    }

    /// The arrivals' line: fitted once there are enough of them, else at the pace of real time
    /// through their mean.
    fn line(points: &[(f64, f64)]) -> Option<(f64, f64)> {
        if points.len() >= SHIFT_FRAMES * 2 {
            return arrival_line(points, true);
        }
        let count = f64::from(u32::try_from(points.len()).ok().filter(|&count| count > 0)?);
        Some((1.0, points.iter().map(|&(remote, local)| local - remote).sum::<f64>() / count))
    }

    /// How far the late arrivals lie behind the median, measured over the arrivals before the
    /// newest [`SHIFT_FRAMES`] (a shift of the two consoles' ticks is rebased before it reaches
    /// them), remembered and decaying by [`RESERVE_DECAY`].
    fn measure_reserve(&mut self, local: u32, points: &[(f64, f64)], line: (f64, f64)) {
        if self.reserve_at == Some(local) {
            return;
        }
        let elapsed = self.reserve_at.map_or(0.0, |at| f64::from(local.wrapping_sub(at)));
        self.reserve_at = Some(local);
        let settled = points.len().saturating_sub(SHIFT_FRAMES);
        let measured = if settled >= SHIFT_FRAMES * 2 {
            let older = lateness(&points[..settled], line);
            percentile(&older, 95) - percentile(&older, 50)
        } else {
            0.0
        };
        self.reserve = (-elapsed).mul_add(RESERVE_DECAY, self.reserve).max(measured).max(0.0);
    }

    /// Keeps only the newest frames when they all arrived later, or all earlier, than the older
    /// arrivals' line lets them: the two consoles' ticks moved apart, which jitter does not do (a
    /// run on time among them would show it).
    fn rebase(&mut self) {
        if self.arrivals.len() < SHIFT_FRAMES * 3 {
            return;
        }
        let points = relative(&self.arrivals);
        let split = points.len() - SHIFT_FRAMES;
        let Some(line) = arrival_line(&points[..split], false) else { return };
        let older = lateness(&points[..split], line);
        let newer = lateness(&points[split..], line);
        if newer[0] > percentile(&older, 95) + SHIFT_TICKS || newer[newer.len() - 1] < older[0] - SHIFT_TICKS {
            self.arrivals.drain(..split);
        }
    }

    /// The remote moment to show at `local`, never earlier than the last one nor past the newest
    /// frame: the moment that arrives as late behind the arrivals' line as the late arrivals did
    /// (the 95th percentile, or the median and the reserve), a margin and the run allowance before
    /// `local`, approached at the sender's pace, at most [`NEAR_RATE`] faster or slower near it
    /// and [`FAR_RATE`] further off or while the arrivals are few, or at once when it is more than
    /// [`SNAP_TICKS`] away.
    fn next(&mut self, local: u32) -> Option<f64> {
        let newest = f64::from(self.newest?);
        let &(base_local, base_remote) = self.arrivals.front()?;
        let points = relative(&self.arrivals);
        let line = Self::line(&points)?;
        let (slope, intercept) = line;
        self.pace = slope.recip();
        self.measure_reserve(local, &points, line);
        let spread = lateness(&points, line);
        let allowance = f64::from(self.allowance);
        let late = percentile(&spread, 95).max(percentile(&spread, 50) + self.reserve).min(spread[0] + MAX_DELAY - DELAY_MARGIN - allowance);
        let target = f64::from(base_remote) + (ticks_from(local, base_local) - intercept - late - DELAY_MARGIN) / slope - allowance;
        self.delay = newest - target;
        let shown = match self.shown {
            None => target.min(newest),
            Some((previous, at)) if at == local => previous,
            Some((previous, at)) => {
                let ticks = f64::from(local.wrapping_sub(at));
                let expected = ticks.mul_add(self.pace, previous);
                let distance = target - expected;
                let shown = if distance.abs() > SNAP_TICKS {
                    target
                } else {
                    let settling = self.arrivals.len() < ARRIVALS;
                    let (gain, rate) = if settling || distance.abs() > FAR_TICKS { (FAR_GAIN, FAR_RATE) } else { (NEAR_GAIN, NEAR_RATE) };
                    let most = rate * self.pace;
                    let mut change = (distance * gain).clamp(-most, most);
                    let headroom = newest - expected - allowance;
                    if headroom < HEADROOM_TICKS {
                        change = change.min(-(FAR_GAIN * (HEADROOM_TICKS - headroom)).min(FAR_RATE) * self.pace);
                    }
                    change.mul_add(ticks, expected)
                };
                // Past the newest frame there is nothing to show: a stream that stops resumes
                // where it stopped rather than from a moment it has to catch up with.
                shown.max(previous).min(newest.max(previous))
            }
        };
        self.shown = Some((shown, local));
        Some(shown)
    }
}

/// The remote tick `time` falls in.
#[expect(clippy::cast_possible_truncation, clippy::cast_sign_loss, reason = "a remote tick; an early moment before tick 0 is tick 0")]
fn floor_tick(time: f64) -> u32 {
    time.floor() as u32
}

/// How far `time` lies from tick `before` to tick `after`.
#[expect(clippy::cast_possible_truncation, reason = "a fraction")]
fn fraction(time: f64, before: u32, after: u32) -> f32 {
    ((time - f64::from(before)) / f64::from(after - before)) as f32
}

fn dot4(a: [f32; 4], b: [f32; 4]) -> f32 {
    a[0].mul_add(b[0], a[1].mul_add(b[1], a[2].mul_add(b[2], a[3] * b[3])))
}

fn normalize(value: [f32; 4]) -> [f32; 4] {
    let squared = dot4(value, value);
    if squared > 0.0 {
        let scale = squared.sqrt().recip();
        value.map(|lane| lane * scale)
    } else {
        value
    }
}

/// The rotation `amount` of the way from `from` to `to`, on the shorter arc.
fn slerp(from: [f32; 4], to: [f32; 4], amount: f32) -> [f32; 4] {
    let mut from = from;
    let mut cosine = dot4(from, to);
    if cosine < 0.0 {
        from = from.map(|lane| -lane);
        cosine = -cosine;
    }
    if cosine > SLERP_LINEAR {
        return normalize(std::array::from_fn(|lane| (to[lane] - from[lane]).mul_add(amount, from[lane])));
    }
    let angle = cosine.acos();
    let sine = angle.sin();
    let (first, second) = (((1.0 - amount) * angle).sin() / sine, (amount * angle).sin() / sine);
    std::array::from_fn(|lane| from[lane].mul_add(first, to[lane] * second))
}

/// A bone `amount` of the way from `first` to `second`, as the Skate 2 port's pose blend does it
/// (`AnimCommandSystem::Blend`): the scale and translation lerped, the rotation lerped on the
/// shorter arc and normalized.
fn blend(first: &[f32; BONE_LANES], second: &[f32; BONE_LANES], amount: f32) -> [f32; BONE_LANES] {
    let lerp = |lane: usize| (second[lane] - first[lane]).mul_add(amount, first[lane]);
    let positive = dot4([first[4], first[5], first[6], first[7]], [second[4], second[5], second[6], second[7]]) > 0.0;
    let rotation = normalize(std::array::from_fn(|index| {
        let lane = 4 + index;
        if positive { lerp(lane) } else { -((second[lane] + first[lane]).mul_add(amount, -first[lane])) }
    }));
    std::array::from_fn(|lane| match lane {
        4..=7 => rotation[lane - 4],
        _ => lerp(lane),
    })
}

/// The camera moves farther than this (m) between two samples: a cut, not blended.
const CAMERA_CUT: f32 = 4.0;

/// A camera `amount` of the way from `first` to `second`: the position and field of view lerped,
/// the rotation lerped on the shorter arc and normalized; a cut keeps `first`.
fn blend_camera(first: &[f32; CAMERA_VALUES], second: &[f32; CAMERA_VALUES], amount: f32) -> [f32; CAMERA_VALUES] {
    let moved: f32 = (0..3).map(|axis| (second[axis] - first[axis]) * (second[axis] - first[axis])).sum();
    if moved > CAMERA_CUT * CAMERA_CUT {
        return *first;
    }
    let lerp = |value: usize| (second[value] - first[value]).mul_add(amount, first[value]);
    let positive = dot4([first[3], first[4], first[5], first[6]], [second[3], second[4], second[5], second[6]]) > 0.0;
    let rotation = normalize(std::array::from_fn(|index| {
        let value = 3 + index;
        if positive { lerp(value) } else { -((second[value] + first[value]).mul_add(amount, -first[value])) }
    }));
    std::array::from_fn(|value| match value {
        3..=6 => rotation[value - 3],
        _ => lerp(value),
    })
}

/// The header at a moment between two frames: the frame before's, its root rotation and position
/// moved toward the frame after's by the amount given.
fn header_at(before: &NetFrame, after: Option<(&NetFrame, f32)>) -> [u32; HEADER_WORDS] {
    let mut words = before.header;
    let Some((after, amount)) = after else { return words };
    let lane = |frame: &NetFrame, index: usize| f32::from_bits(frame.header[ROOT_WORD + index]);
    let rotation = slerp(std::array::from_fn(|index| lane(before, index)), std::array::from_fn(|index| lane(after, index)), amount);
    for (index, value) in rotation.iter().enumerate() {
        words[ROOT_WORD + index] = value.to_bits();
    }
    for index in 4..7 {
        let (from, to) = (lane(before, index), lane(after, index));
        words[ROOT_WORD + index] = (to - from).mul_add(amount, from).to_bits();
    }
    words
}

/// One tick of a remote skater ready to present.
#[derive(Clone, Debug, PartialEq)]
pub struct Shown {
    /// The header of the moment shown: the root blended, the other words of the frame before it.
    pub header: [u32; HEADER_WORDS],
    /// The pose of the moment shown, blended between the samples around it.
    pub pose: Vec<[f32; BONE_LANES]>,
    /// A teleport lies between the moment shown last and this one: the presentation does not
    /// blend across it.
    pub teleported: bool,
    /// The moment shown, in the sender's ticks.
    pub moment: f64,
    /// The audio record of the frame the moment falls in: its floats (from the newest sample) and
    /// words.
    pub audio_floats: Vec<f32>,
    pub audio_words: Vec<u32>,
    /// The challenge state of the frame the moment falls in (the game's words).
    pub facts: Vec<u32>,
    /// The moment falls in the same tick as the one shown before: the tick's one-off events were
    /// heard already.
    pub repeated: bool,
    /// The player's game camera at the moment shown (position, rotation quaternion, vertical field
    /// of view), blended between the samples around it; none before a sample carried one.
    pub camera: Option<[f32; CAMERA_VALUES]>,
}

/// A remote player's skater.
#[derive(Default)]
struct RemoteSkater {
    frames: BTreeMap<u32, NetFrame>,
    playout: Playout,
    /// The local tick the last frame arrived on, and the newest sample's tick.
    last_arrival: Option<u32>,
    last_sample: Option<u32>,
    /// The last tick of the newest run, whose spacing from the run before is the playout's
    /// allowance.
    last_run_end: Option<u32>,
    /// The remote tick the last moment shown fell in.
    shown_tick: Option<u32>,
    /// Local ticks that showed a moment at or past the newest sample (the pose held there), and
    /// the ticks counted, for the log.
    held: (u32, u32),
    /// The runs and the samples received, for the log.
    received: (u32, u32),
}

impl RemoteSkater {
    /// A frame arrived on `local_tick`, the last of its run when `run_end`. While this console's
    /// ticks are held (`paced` false) its arrival says nothing of when frames come, and the
    /// playout does not count it.
    fn receive(&mut self, local_tick: u32, frame: NetFrame, paced: bool, run_end: bool) {
        if paced {
            self.playout.arrived(local_tick, frame.tick);
        } else {
            self.playout.held(frame.tick);
        }
        if run_end && self.last_run_end.is_none_or(|last| tick_before(last, frame.tick)) {
            // The spacing of the sender's runs; a wider one is a loss, a tick's a teleport's.
            if let Some(spacing) = self.last_run_end.map(|last| frame.tick.wrapping_sub(last)).filter(|spacing| (2..=INTERVAL).contains(spacing)) {
                self.playout.allowance = spacing;
            }
            self.last_run_end = Some(frame.tick);
        }
        if frame.pose.is_some() && self.last_sample.is_none_or(|last| tick_before(last, frame.tick)) {
            self.last_sample = Some(frame.tick);
        }
        self.received.0 += u32::from(run_end);
        self.received.1 += u32::from(frame.pose.is_some());
        self.frames.insert(frame.tick, frame);
        while self.frames.len() > KEPT_FRAMES {
            self.frames.pop_first();
        }
        self.last_arrival = Some(local_tick);
    }

    /// Whether a frame with the teleport bit lies after `before` up to `through`.
    fn teleported(&self, before: u32, through: u32) -> bool {
        before < through && self.frames.range(before + 1..=through).any(|(_, frame)| frame.header[FLAGS_WORD] & TELEPORT_FLAG != 0)
    }

    /// The frames around `time`: the newest at or before it, and the oldest after it with how far
    /// toward it `time` lies, unless none has come yet or a teleport parts them.
    fn around(&self, time: f64) -> Option<(&NetFrame, Option<(&NetFrame, f32)>)> {
        let (&before_tick, before) = self.frames.range(..=floor_tick(time)).next_back()?;
        let after = self
            .frames
            .range(before_tick + 1..)
            .next()
            .filter(|&(&after_tick, _)| f64::from(before_tick) < time && !self.teleported(before_tick, after_tick))
            .map(|(&after_tick, frame)| (frame, fraction(time, before_tick, after_tick)));
        Some((before, after))
    }

    /// The pose at `time`: the samples around it blended where no teleport parts them, else the
    /// newest sample at or before it.
    fn pose(&self, time: f64) -> Option<Vec<[f32; BONE_LANES]>> {
        let (&before_tick, before) = self.frames.range(..=floor_tick(time)).rev().find(|(_, frame)| frame.pose.is_some())?;
        let before_pose = before.pose.as_ref()?;
        let after = self.frames.range(before_tick + 1..).find(|(_, frame)| frame.pose.is_some());
        match after {
            Some((&after_tick, after)) if f64::from(before_tick) < time && !self.teleported(before_tick, after_tick) => {
                let after_pose = after.pose.as_ref()?;
                if after_pose.len() != before_pose.len() {
                    return Some(before_pose.clone());
                }
                let amount = fraction(time, before_tick, after_tick);
                Some(before_pose.iter().zip(after_pose).map(|(a, b)| blend(a, b, amount)).collect())
            }
            _ => Some(before_pose.clone()),
        }
    }

    /// The camera at `time`: the samples around it blended where no teleport parts them, else the
    /// newest sample at or before it; none before a sample carried a camera.
    fn camera(&self, time: f64) -> Option<[f32; CAMERA_VALUES]> {
        let has = |frame: &NetFrame| frame.camera.len() == CAMERA_VALUES;
        let (&before_tick, before) = self.frames.range(..=floor_tick(time)).rev().find(|(_, frame)| has(frame))?;
        let first: [f32; CAMERA_VALUES] = before.camera.as_slice().try_into().ok()?;
        match self.frames.range(before_tick + 1..).find(|(_, frame)| has(frame)) {
            Some((&after_tick, after)) if f64::from(before_tick) < time && !self.teleported(before_tick, after_tick) => {
                let second: [f32; CAMERA_VALUES] = after.camera.as_slice().try_into().ok()?;
                Some(blend_camera(&first, &second, fraction(time, before_tick, after_tick)))
            }
            _ => Some(first),
        }
    }

    /// Picks this local tick's remote moment and blends it; none while the skater's frames have
    /// stopped coming or before its first sample.
    fn show(&mut self, local_tick: u32) -> Option<Shown> {
        let stale = self.last_arrival.is_none_or(|arrival| local_tick.wrapping_sub(arrival) > STALE_TICKS);
        let time = self.playout.next(local_tick)?;
        if stale {
            return None;
        }
        self.held.1 += 1;
        if self.last_sample.is_some_and(|sample| time >= f64::from(sample)) {
            self.held.0 += 1;
        }
        let (before, after) = self.around(time)?;
        let header = header_at(before, after);
        let (audio_floats, audio_words, facts) = (before.audio_floats.clone(), before.audio_words.clone(), before.hud.clone());
        let pose = self.pose(time)?;
        let camera = self.camera(time);
        let tick = floor_tick(time);
        let teleported = self.shown_tick.is_some_and(|shown| self.teleported(shown, tick));
        let repeated = self.shown_tick == Some(tick);
        self.shown_tick = Some(tick);
        let keep = tick.saturating_sub(KEPT_BEHIND);
        self.frames = self.frames.split_off(&keep);
        Some(Shown { header, pose, teleported, moment: time, audio_floats, audio_words, facts, repeated, camera })
    }
}

/// The other players' skaters of this console, by user id, and this console's ticks.
#[derive(Default)]
pub struct Skaters {
    local_tick: u32,
    last_tick: Option<Instant>,
    by_user: HashMap<u64, RemoteSkater>,
}

impl Skaters {
    /// One of this console's simulation ticks passed.
    pub fn tick(&mut self) {
        self.local_tick = self.local_tick.wrapping_add(1);
        self.last_tick = Some(Instant::now());
    }

    /// This console's tick, which stamps its own frames and the arrivals of the others'.
    #[must_use]
    pub fn local_tick(&self) -> u32 {
        self.local_tick
    }

    /// A frame of `user_id`'s skater, the last of its run when `run_end`.
    pub fn receive(&mut self, user_id: u64, frame: NetFrame, run_end: bool) {
        let paced = self.last_tick.is_some_and(|at| at.elapsed() < HELD_AFTER);
        self.by_user.entry(user_id).or_default().receive(self.local_tick, frame, paced, run_end);
    }

    /// `user_id`'s skater at this tick, if it shows.
    pub fn show(&mut self, user_id: u64) -> Option<Shown> {
        let local_tick = self.local_tick;
        self.by_user.get_mut(&user_id)?.show(local_tick)
    }

    /// What this console holds of `user_id`'s skater, for the log: its frames, the newest frame's
    /// tick, and the local tick the last one arrived on; none before its first frame.
    #[must_use]
    pub fn status(&self, user_id: u64) -> Option<(usize, u32, u32)> {
        let skater = self.by_user.get(&user_id)?;
        Some((skater.frames.len(), skater.playout.newest.unwrap_or(0), skater.last_arrival.unwrap_or(0)))
    }

    /// The ticks `user_id`'s skater was held at its newest sample and the ticks counted since the
    /// last call.
    pub fn take_held(&mut self, user_id: u64) -> (u32, u32) {
        self.by_user.get_mut(&user_id).map_or((0, 0), |skater| std::mem::take(&mut skater.held))
    }

    /// The runs and the samples of `user_id`'s skater received since the last call.
    pub fn take_received(&mut self, user_id: u64) -> (u32, u32) {
        self.by_user.get_mut(&user_id).map_or((0, 0), |skater| std::mem::take(&mut skater.received))
    }

    /// `user_id` left: its skater goes.
    pub fn forget(&mut self, user_id: u64) {
        self.by_user.remove(&user_id);
    }

    /// The game was left: every skater goes.
    pub fn clear(&mut self) {
        self.by_user.clear();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn near(a: f64, b: f64) -> bool {
        (a - b).abs() < 1e-9
    }

    fn frame(tick: u32) -> NetFrame {
        NetFrame { tick, header: [0; HEADER_WORDS], pose: None, twist: [0.0; 4], camera: Vec::new(), audio_floats: Vec::new(), audio_words: Vec::new(), hud: Vec::new() }
    }

    /// A frame with its root and one bone at `x`.
    fn posed(tick: u32, x: f32) -> NetFrame {
        let mut posed = frame(tick);
        posed.header[ROOT_WORD + 3] = 1.0_f32.to_bits();
        posed.header[ROOT_WORD + 4] = x.to_bits();
        posed.pose = Some(vec![[1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, x, 0.0, 0.0, 0.0]]);
        posed
    }

    fn root_x(skater: &RemoteSkater, time: f64) -> f32 {
        let (before, after) = skater.around(time).unwrap();
        f32::from_bits(header_at(before, after)[ROOT_WORD + 4])
    }

    /// Every tick of a sender's stream in runs of `interval`, each arriving whole on the local
    /// tick `arrival` gives its last tick, shown each local tick to `until`: the moment shown and
    /// the newest sample arrived. A run's last tick is a sample, and with `every` all its ticks.
    fn play(interval: u32, every: bool, until: u32, arrival: impl Fn(u32) -> u32) -> Vec<(f64, u32)> {
        let mut skater = RemoteSkater::default();
        let mut frames: Vec<(u32, u32)> = (0..until).map(|tick| (arrival(tick.div_ceil(interval) * interval), tick)).collect();
        frames.sort_unstable();
        let mut frames = frames.into_iter().peekable();
        let mut newest: Option<u32> = None;
        let mut shown = Vec::new();
        for local in 0..until {
            while let Some((_, tick)) = frames.next_if(|&(at, _)| at <= local) {
                let mut frame = posed(tick, 0.0);
                if every || tick % interval == 0 {
                    newest = newest.max(Some(tick));
                } else {
                    frame.pose = None;
                }
                skater.receive(local, frame, true, tick % interval == 0);
            }
            if let (Some(time), Some(newest)) = (skater.playout.next(local), newest) {
                shown.push((time, newest));
            }
        }
        shown
    }

    #[test]
    fn playout_follows_the_late_arrivals_without_stopping_or_jumping() {
        let mut playout = Playout::default();
        // Each frame arrives ten ticks after its tick, every fifth three later still, until from
        // frame 140 on every fifth arrives nine later.
        let arrival = |remote: u32| remote + 10 + if remote % 5 == 0 { if remote < 140 { 3 } else { 9 } } else { 0 };
        let mut previous: Option<f64> = None;
        for local in 0..900_u32 {
            for remote in local.saturating_sub(20)..local {
                if arrival(remote) == local {
                    playout.arrived(local, remote);
                }
            }
            let Some(shown) = playout.next(local) else { continue };
            assert!(playout.next(local).is_some_and(|again| near(again, shown)), "one moment a local tick");
            if local == 120 {
                assert!((shown - (120.0 - 13.0 - DELAY_MARGIN)).abs() < 0.05, "settles at the late arrivals' delay: {shown}");
            }
            if let Some(previous) = previous.filter(|_| local > 40) {
                let step = shown - previous;
                assert!((0.89..1.11).contains(&step), "tick {local} moved {step}");
            }
            previous = Some(shown);
        }
        let shown = previous.unwrap();
        assert!((shown - (899.0 - 19.0 - DELAY_MARGIN)).abs() < 0.25, "keeps pace at the new delay: {shown}");
    }

    #[test]
    fn a_slower_sender_is_shown_at_its_own_even_pace() {
        // A game at 50 ticks a second: each of its ticks takes 1.2 of this console's.
        let shown = play(2, false, 3000, |sample| sample * 6 / 5 + 8 + sample % 7 % 4);
        let late = shown[1000..].iter().filter(|&&(time, newest)| time >= f64::from(newest)).count();
        assert_eq!(late, 0, "ticks held at the newest sample");
        for pair in shown[1000..].windows(2) {
            let step = pair[1].0 - pair[0].0;
            assert!((step / (5.0 / 6.0) - 1.0).abs() < 0.02, "moved {step}");
        }
    }

    #[test]
    fn a_faster_sender_is_shown_at_its_own_even_pace() {
        let shown = play(2, true, 3000, |sample| sample * 11 / 12 + 6 + sample % 5 % 3);
        let late = shown[1000..2600].iter().filter(|&&(time, newest)| time >= f64::from(newest)).count();
        assert_eq!(late, 0, "ticks held at the newest sample");
        for pair in shown[1000..2600].windows(2) {
            let step = pair[1].0 - pair[0].0;
            assert!((step / (12.0 / 11.0) - 1.0).abs() < 0.02, "moved {step}");
        }
    }

    #[test]
    fn runs_of_three_with_jitter_never_hold_the_skater() {
        // The lobby's runs: three ticks each, the last a sample, with a few ticks of jitter.
        let shown = play(INTERVAL, false, 3600, |sample| sample + 6 + sample % 7 % 4);
        let late = shown[600..].iter().filter(|&&(time, newest)| time >= f64::from(newest)).count();
        assert_eq!(late, 0, "ticks held at the newest sample");
        for pair in shown[600..].windows(2) {
            assert!((pair[1].0 - pair[0].0 - 1.0).abs() < 0.02, "moved {}", pair[1].0 - pair[0].0);
        }
    }

    #[test]
    fn a_hitch_of_this_consoles_ticks_leaves_the_pace_alone() {
        let shown = play(2, true, 3600, |sample| {
            let due = sample + 8;
            if due % 180 < 24 { due - due % 180 } else { due }
        });
        let late = shown[600..].iter().filter(|&&(time, newest)| time >= f64::from(newest)).count();
        assert_eq!(late, 0, "ticks held at the newest sample");
        let uneven = shown[600..].windows(2).filter(|pair| (pair[1].0 - pair[0].0 - 1.0).abs() > 0.05).count();
        assert!(uneven * 100 < shown.len() - 600, "{uneven} uneven steps");
    }

    #[test]
    fn a_stream_that_stops_is_shown_to_its_newest_frame() {
        // Runs of two ticks arriving eight ticks after their last tick, none after tick 600: the moment shown runs on to
        // the newest frame and stands there, so what waits for a tick of that player's (the challenge stream) goes on.
        let shown = play(2, false, 700, |sample| if sample <= 600 { sample + 8 + sample % 3 } else { u32::MAX });
        let reached = shown.iter().position(|&(time, _)| time >= 600.0).expect("the newest frame shown");
        assert!(reached < 640, "reached the newest frame on local tick {reached}");
        assert!(shown[reached..].iter().all(|&(time, newest)| time == 600.0 && newest == 600), "stands at the newest frame");
    }

    #[test]
    fn a_stream_that_stops_resumes_where_it_stopped() {
        let shown = play(2, false, 1400, |sample| (if sample <= 600 { sample } else { sample + 90 }) + 8 + sample % 3);
        let resumed = shown.iter().position(|&(_, newest)| newest > 600).unwrap();
        let held = shown[resumed + 60..].iter().filter(|&&(time, newest)| time >= f64::from(newest)).count();
        assert_eq!(held, 0, "held at the newest sample after the stream resumed");
        for pair in shown[resumed..].windows(2) {
            assert!(pair[1].0 - pair[0].0 < 2.5, "a jump after the stream resumed");
        }
    }

    #[test]
    fn a_lost_run_is_bridged_by_the_samples_around_it() {
        let mut skater = RemoteSkater::default();
        let mut newest_sample = 0;
        for run in 0..40_u32 {
            let last = run * 3 + 2;
            let lost = run == 30;
            for tick in run * 3..=last {
                if !lost {
                    let mut frame = posed(tick, 0.0);
                    if tick != last {
                        frame.pose = None;
                    }
                    skater.receive(last + 2, frame, true, tick == last);
                }
            }
            if !lost {
                newest_sample = last;
            }
            for local in last + 2..last + 5 {
                if let Some(shown) = skater.playout.next(local) {
                    assert!(shown <= f64::from(newest_sample), "tick {local} shows {shown}, past the newest sample {newest_sample}");
                }
            }
        }
        assert_eq!(skater.playout.allowance, 3);
    }

    #[test]
    fn a_hold_keeps_the_newest_frames_and_stamped_ones_stay_bounded() {
        let mut skater = RemoteSkater::default();
        for tick in 0..1800 {
            skater.receive(0, posed(tick, 0.0), false, tick % 3 == 2);
        }
        assert_eq!(skater.frames.len(), KEPT_FRAMES);
        assert_eq!(skater.frames.keys().next(), Some(&(1800 - u32::try_from(KEPT_FRAMES).unwrap())));
        assert_eq!(skater.frames.keys().next_back(), Some(&1799));
        for tick in 0..10_000 {
            skater.receive(1, posed(u32::MAX - tick, 0.0), true, false);
        }
        assert_eq!(skater.frames.len(), KEPT_FRAMES);
    }

    #[test]
    fn a_lost_frame_is_filled_from_the_frames_around_it() {
        let mut skater = RemoteSkater::default();
        skater.frames.insert(10, posed(10, 0.0));
        skater.frames.insert(12, posed(12, 2.0));
        assert!((root_x(&skater, 11.0) - 1.0).abs() < 1e-5, "the root halfway");
        assert!((skater.pose(11.0).unwrap()[0][8] - 1.0).abs() < 1e-5, "the pose halfway");
        assert!((root_x(&skater, 10.5) - 0.5).abs() < 1e-5, "between ticks");
        assert!((root_x(&skater, 12.5) - 2.0).abs() < 1e-5, "held past the newest frame");
        let mut teleported = posed(12, 9.0);
        teleported.header[FLAGS_WORD] = TELEPORT_FLAG;
        skater.frames.insert(12, teleported);
        assert!(root_x(&skater, 11.0).abs() < 1e-5, "no blend across a teleport");
    }

    #[test]
    fn the_camera_blends_between_samples_and_holds_across_a_cut() {
        let quarter = std::f32::consts::FRAC_PI_4;
        let camera = |x: f32, angle: f32, fov: f32| vec![x, 1.0, 0.0, 0.0, (angle / 2.0).sin(), 0.0, (angle / 2.0).cos(), fov];
        let mut skater = RemoteSkater::default();
        assert!(skater.camera(10.0).is_none(), "no camera before a sample carried one");
        let mut first = posed(10, 0.0);
        first.camera = camera(0.0, 0.0, 60.0);
        let mut second = posed(12, 0.0);
        second.camera = camera(2.0, 2.0 * quarter, 70.0);
        skater.frames.insert(10, first);
        skater.frames.insert(12, second);
        let halfway = skater.camera(11.0).unwrap();
        assert!((halfway[0] - 1.0).abs() < 1e-5 && (halfway[7] - 65.0).abs() < 1e-4, "position and field of view halfway: {halfway:?}");
        assert!((halfway[4] - (quarter / 2.0).sin()).abs() < 1e-3 && (dot4([halfway[3], halfway[4], halfway[5], halfway[6]], [halfway[3], halfway[4], halfway[5], halfway[6]]) - 1.0).abs() < 1e-5, "the rotation halfway, normalized");
        assert_eq!(skater.camera(12.5).unwrap()[0], 2.0, "held past the newest sample");
        let mut cut = posed(12, 0.0);
        cut.camera = camera(30.0, 0.0, 60.0);
        skater.frames.insert(12, cut);
        assert_eq!(skater.camera(11.0).unwrap()[0], 0.0, "a cut is not blended");
    }

    #[test]
    fn a_shown_skater_reports_the_teleport_it_passes_once() {
        let mut skaters = Skaters::default();
        let mut shown = Vec::new();
        for local in 0..400_u32 {
            skaters.tick();
            if local % 3 == 2 {
                for tick in local - 2..=local {
                    let mut frame = posed(tick, 0.0);
                    if tick == 200 {
                        frame.header[FLAGS_WORD] = TELEPORT_FLAG;
                    }
                    if tick != local {
                        frame.pose = None;
                    }
                    skaters.receive(7, frame, tick == local);
                }
            }
            if let Some(frame) = skaters.show(7) {
                shown.push(frame.teleported);
            }
        }
        assert_eq!(shown.iter().filter(|&&teleported| teleported).count(), 1);
    }

    #[test]
    fn a_skater_whose_frames_stop_no_longer_shows() {
        let mut skaters = Skaters::default();
        for local in 0..120_u32 {
            skaters.tick();
            let mut frame = posed(local, 0.0);
            frame.pose = Some(vec![[1.0; BONE_LANES]]);
            skaters.receive(3, frame, true);
            let _ = skaters.show(3);
        }
        assert!(skaters.show(3).is_some());
        for _ in 0..=STALE_TICKS {
            skaters.tick();
        }
        assert!(skaters.show(3).is_none());
        skaters.forget(3);
        assert!(skaters.show(3).is_none());
    }

    #[test]
    fn bones_blend_on_the_shorter_arc() {
        let half = std::f32::consts::FRAC_1_SQRT_2;
        let a = [1.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0];
        // The same rotation as `half` about z, negated: the blend must not pass through zero.
        let b = [1.0, 1.0, 1.0, 1.0, 0.0, 0.0, -half, -half, 2.0, 0.0, 0.0, 1.0];
        let mid = blend(&a, &b, 0.5);
        let length = dot4([mid[4], mid[5], mid[6], mid[7]], [mid[4], mid[5], mid[6], mid[7]]);
        assert!((length - 1.0).abs() < 1e-5);
        assert!(mid[7] > 0.9 && mid[6] > 0.3, "{mid:?}");
        assert!((mid[8] - 1.0).abs() < 1e-6);
    }
}
