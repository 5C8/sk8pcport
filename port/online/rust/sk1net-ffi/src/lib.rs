//! The C interface of the online client for the game (`port/online/include/sk1net.h`). Every
//! function takes the client handle `sk1net_connect` made; events come out one at a time from
//! `sk1net_poll`, and what an event points at stays valid until the next poll on that client.
//! The other players' replay frames do not come out as events: they go to their skaters
//! (`sk1net::remote`), which `sk1net_remote_frame` shows a tick at a time.

mod machine;

use sk1net::client::{Client, ClientEvent, Disconnect};
use sk1net::frames::{BONE_LANES, CAMERA_VALUES, HEADER_WORDS, INTERVAL, MAX_BONES, MAX_HUD_WORDS, MAX_RUN, MAX_VALUES, NetFrame, PLAYING_INTERVAL};
use sk1net::protocol::{ATTRIBUTES, Attributes, ClientMessage, GameResult, MAX_ATTRIBUTE_VALUE, MAX_PLAYERS, PlayNow, Preference, ServerMessage};
use sk1net::remote::{FLAGS_WORD, Skaters, TELEPORT_FLAG};
use std::collections::VecDeque;
use std::ffi::{CStr, CString, c_char, c_int, c_void};

/// A 64-bit member of the interface's structures, at a multiple of 8 bytes in every build: the game's compiler puts it
/// there on Windows and (`-malign-double`) on 32-bit Linux, where Rust's own `u64` and `f64` go at multiples of 4.
#[derive(Clone, Copy)]
#[repr(C, align(8))]
pub struct Wide<T>(pub T);

/// `Sk1NetPlayer`.
#[repr(C)]
pub struct Sk1NetPlayer {
    pub user_id: Wide<u64>,
    pub name: *const c_char,
    pub participant: u32,
    pub slot: u32,
}

/// `Sk1NetStats`.
#[repr(C)]
pub struct Sk1NetStats {
    pub user_id: Wide<u64>,
    pub ranking: i32,
    pub time: f32,
    pub score: u32,
    pub finish_reason: u32,
    pub progression_points: u32,
}

/// `Sk1NetGame`.
#[repr(C)]
pub struct Sk1NetGame {
    pub game: u32,
    pub attributes: [*const c_char; ATTRIBUTES],
    pub participants: u32,
    pub observers: u32,
    pub max_participants: u32,
}

/// `Sk1NetLobby`: a game of the lobby browser's list.
#[repr(C)]
pub struct Sk1NetLobby {
    pub game: u32,
    pub challenge_type: *const c_char,
    pub challenge_key: *const c_char,
    pub max_players: u32,
    pub phase: u32,
    pub names: [*const c_char; MAX_PLAYERS],
    pub player_count: u32,
}

/// `Sk1NetFrame`: one tick of the local skater.
#[repr(C)]
pub struct Sk1NetFrame {
    pub header: [u32; HEADER_WORDS],
    pub pose: *const f32,
    pub pose_bones: u32,
    pub audio_floats: *const f32,
    pub audio_float_count: u32,
    pub audio_words: *const u32,
    pub audio_word_count: u32,
    pub facts: *const u32,
    pub fact_count: u32,
    pub camera: *const f32,
    pub camera_count: u32,
}

/// `Sk1NetShown`: one tick of a remote skater.
#[repr(C)]
pub struct Sk1NetShown {
    pub header: [u32; HEADER_WORDS],
    pub pose: *const f32,
    pub pose_bones: u32,
    pub teleported: u32,
    pub moment: Wide<f64>,
    pub audio_floats: *const f32,
    pub audio_float_count: u32,
    pub audio_words: *const u32,
    pub audio_word_count: u32,
    pub facts: *const u32,
    pub fact_count: u32,
    pub repeated: u32,
    pub camera: [f32; CAMERA_VALUES],
    pub has_camera: u32,
}

/// `Sk1NetEvent`.
#[repr(C)]
pub struct Sk1NetEvent {
    pub kind: u32,
    pub user_id: Wide<u64>,
    pub value64: [Wide<u64>; 2],
    pub value32: [u32; 6],
    pub attributes: [*const c_char; ATTRIBUTES],
    pub data: *const u8,
    pub data_size: u32,
    pub players: *const Sk1NetPlayer,
    pub player_count: u32,
    pub reset_players: [Wide<u64>; MAX_PLAYERS],
    pub stats: *const Sk1NetStats,
    pub stat_count: u32,
    pub games: *const Sk1NetGame,
    pub game_count: u32,
    pub lobbies: *const Sk1NetLobby,
    pub lobby_count: u32,
}

/// `Sk1NetFilter`, `Sk1NetPreference`, `Sk1NetNumber`: a search's parts.
#[repr(C)]
pub struct Sk1NetFilter {
    pub attribute: u32,
    pub value: *const c_char,
}

#[repr(C)]
pub struct Sk1NetPreference {
    pub attribute: u32,
    pub value: *const c_char,
    pub weight: u32,
    pub labels: *const *const c_char,
    pub fits: *const f32,
    pub label_count: u32,
}

#[repr(C)]
pub struct Sk1NetNumber {
    pub attribute: u32,
    pub value: i32,
}

/// The 32-bit game's layout, as `sk1net.h` checks it on its side.
#[cfg(target_pointer_width = "32")]
const _: () = {
    use std::mem::{offset_of, size_of};
    assert!(size_of::<Sk1NetPlayer>() == 24 && size_of::<Sk1NetStats>() == 32);
    assert!(size_of::<Sk1NetShown>() == 280 && offset_of!(Sk1NetShown, moment) == 208 && offset_of!(Sk1NetShown, has_camera) == 276);
    assert!(size_of::<Sk1NetEvent>() == 192 && offset_of!(Sk1NetEvent, user_id) == 8 && offset_of!(Sk1NetEvent, reset_players) == 120);
};

/// The event kinds of `Sk1NetEvent::kind` (`SK1NET_EVENT_*`).
mod event {
    pub const SIGNED_IN: u32 = 1;
    pub const CLOCK: u32 = 2;
    pub const DISCONNECTED: u32 = 3;
    pub const PLAY_NOW_RESULT: u32 = 4;
    pub const RECIPE_STORED: u32 = 5;
    pub const GAME_JOINED: u32 = 6;
    pub const GAME_JOIN_FAILED: u32 = 7;
    pub const PLAYER_JOIN: u32 = 8;
    pub const PLAYER_LEAVE: u32 = 9;
    pub const GAME_LEFT: u32 = 10;
    pub const GAMES: u32 = 11;
    pub const TIMERS: u32 = 12;
    pub const ATTRIBUTES: u32 = 13;
    pub const LOAD_REQUEST: u32 = 14;
    pub const RECIPE_HEAD: u32 = 15;
    pub const RECIPE_DATA: u32 = 16;
    pub const RESET: u32 = 17;
    pub const CHANGE: u32 = 18;
    pub const ALL_PLAYERS_COMPLETE: u32 = 19;
    pub const FINAL_RESULTS: u32 = 20;
    pub const EXIT_POST_CHALLENGE: u32 = 21;
    pub const GAME_REQUEST: u32 = 22;
    pub const BROADCASTED: u32 = 23;
    pub const RENAMED: u32 = 25;
    pub const SCRIPTED: u32 = 26;
    pub const CHAT_ENABLED: u32 = 27;
    pub const CHAT: u32 = 28;
    pub const CHALLENGE_OPTION: u32 = 29;
    pub const CHALLENGE_ENDED: u32 = 30;
    pub const LOBBIES: u32 = 31;
    pub const LOBBY_JOIN: u32 = 32;
}

/// The kinds of `SK1NET_EVENT_DISCONNECTED`'s `value32[0]`.
mod disconnect {
    pub const UNREACHABLE: u32 = 1;
    pub const REFUSED: u32 = 2;
    pub const CLOSED: u32 = 3;
    pub const TIMED_OUT: u32 = 4;
    pub const NETWORK: u32 = 5;
}

/// What the current event points at.
#[derive(Default)]
struct Storage {
    strings: Vec<CString>,
    players: Vec<Sk1NetPlayer>,
    stats: Vec<Sk1NetStats>,
    games: Vec<Sk1NetGame>,
    lobbies: Vec<Sk1NetLobby>,
    data: Vec<u8>,
}

impl Storage {
    fn string(&mut self, text: &str) -> *const c_char {
        let text = CString::new(text.replace('\0', "")).unwrap_or_default();
        let pointer = text.as_ptr();
        self.strings.push(text);
        pointer
    }

    fn attributes(&mut self, attributes: &Attributes) -> [*const c_char; ATTRIBUTES] {
        std::array::from_fn(|index| self.string(&attributes[index]))
    }
}

/// `Sk1NetClient`.
pub struct Sk1NetClient {
    client: Client,
    pending: VecDeque<ClientEvent>,
    storage: Storage,
    skaters: Skaters,
    /// The local skater's ticks of the run being gathered.
    run: Run,
    /// The pose and audio record `sk1net_remote_frame` wrote last.
    shown_pose: Vec<f32>,
    shown_audio_floats: Vec<f32>,
    shown_audio_words: Vec<u32>,
    shown_facts: Vec<u32>,
}

fn text(pointer: *const c_char) -> String {
    if pointer.is_null() {
        return String::new();
    }
    // SAFETY: the game passes NUL-terminated strings that live through the call.
    unsafe { CStr::from_ptr(pointer) }.to_string_lossy().into_owned()
}

fn value(pointer: *const c_char) -> String {
    let mut value = text(pointer);
    while value.len() > MAX_ATTRIBUTE_VALUE {
        value.pop();
    }
    value
}

/// # Safety
/// `count` items live at `pointer` (or `count` is 0).
unsafe fn items<'a, T>(pointer: *const T, count: u32) -> &'a [T] {
    if pointer.is_null() || count == 0 {
        return &[];
    }
    // SAFETY: the caller's promise.
    unsafe { std::slice::from_raw_parts(pointer, count as usize) }
}

fn client<'a>(handle: *mut Sk1NetClient) -> Option<&'a mut Sk1NetClient> {
    // SAFETY: the game passes the handle `sk1net_connect` returned, or null.
    unsafe { handle.as_mut() }
}

fn send(handle: *mut Sk1NetClient, message: ClientMessage) {
    if let Some(client) = client(handle) {
        client.client.send(message);
    }
}

/// The version this game and its server have to share, a text that is never freed.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_version() -> *const c_char {
    sk1net::VERSION_Z.as_ptr().cast()
}

/// Starts connecting to `server` (`host:port`) as `nickname`; the handle is freed with
/// `sk1net_destroy`.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_connect(server: *const c_char, nickname: *const c_char, version: *const c_char) -> *mut Sk1NetClient {
    sk1net::build().install();
    let client = Client::connect(&text(server), &text(nickname), &text(version), machine::hardware_ids());
    Box::into_raw(Box::new(Sk1NetClient { client, pending: VecDeque::new(), storage: Storage::default(), skaters: Skaters::default(),
        run: Run::default(),
        shown_pose: Vec::new(),
        shown_audio_floats: Vec::new(),
        shown_audio_words: Vec::new(),
        shown_facts: Vec::new(),
    }))
}

/// Ends the connection (telling the server) and frees the handle.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_destroy(handle: *mut Sk1NetClient) {
    if !handle.is_null() {
        // SAFETY: the handle came from `sk1net_connect` and is not used after this.
        drop(unsafe { Box::from_raw(handle) });
    }
}

/// The build's short name, for the log.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_build_id(buffer: *mut c_char, size: u32) {
    if buffer.is_null() || size == 0 {
        return;
    }
    let id = sk1net::build().id();
    let length = id.len().min(size as usize - 1);
    // SAFETY: the game passes a buffer of `size` bytes.
    unsafe {
        std::ptr::copy_nonoverlapping(id.as_ptr().cast::<c_char>(), buffer, length);
        *buffer.add(length) = 0;
    }
}

/// The words of a frame's header (`SkaterPresentation::Data`), for the game to check its layout.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_header_words() -> u32 {
    HEADER_WORDS as u32
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_set_loading(handle: *mut Sk1NetClient, loading: c_int) {
    if let Some(client) = client(handle) {
        client.client.set_loading(loading != 0);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_play_now(
    handle: *mut Sk1NetClient,
    kind: u32,
    filters: *const Sk1NetFilter,
    filter_count: u32,
    preferences: *const Sk1NetPreference,
    preference_count: u32,
    numbers: *const Sk1NetNumber,
    number_count: u32,
    max_players: u32,
) {
    let attribute = |index: u32| u8::try_from(index).ok().filter(|&index| usize::from(index) < ATTRIBUTES);
    // SAFETY: the game passes arrays of the counts it gives.
    let (filters, preferences, numbers) = unsafe { (items(filters, filter_count), items(preferences, preference_count), items(numbers, number_count)) };
    let play = PlayNow {
        kind: u8::try_from(kind).unwrap_or(u8::MAX),
        filters: filters.iter().filter_map(|filter| Some((attribute(filter.attribute)?, value(filter.value)))).collect(),
        preferences: preferences
            .iter()
            .filter_map(|preference| {
                // SAFETY: as above, `label_count` labels and fits.
                let (labels, fits) = unsafe { (items(preference.labels, preference.label_count), items(preference.fits, preference.label_count)) };
                Some(Preference {
                    attribute: attribute(preference.attribute)?,
                    value: value(preference.value),
                    weight: preference.weight,
                    fits: labels.iter().zip(fits).map(|(&label, &fit)| (value(label), fit)).collect(),
                })
            })
            .collect(),
        numbers: numbers.iter().filter_map(|number| Some((attribute(number.attribute)?, number.value))).collect(),
        max_players: u8::try_from(max_players).unwrap_or(0),
    };
    send(handle, ClientMessage::PlayNow(play));
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_cancel_play_now(handle: *mut Sk1NetClient) {
    send(handle, ClientMessage::CancelPlayNow);
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_join_game(handle: *mut Sk1NetClient, game: u32, participant: c_int) {
    send(handle, ClientMessage::JoinGame { game, participant: participant != 0 });
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_leave_game(handle: *mut Sk1NetClient) {
    send(handle, ClientMessage::LeaveGame);
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_store_recipe(handle: *mut Sk1NetClient, data: *const c_void, size: u32) {
    // SAFETY: the game passes `size` bytes.
    let data = unsafe { items(data.cast::<u8>(), size) }.to_vec();
    send(handle, ClientMessage::StoreRecipe(data));
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_list_games(handle: *mut Sk1NetClient, has_filter: c_int, attribute: u32, filter_value: *const c_char, allow_full: c_int) {
    let filter = (has_filter != 0).then(|| u8::try_from(attribute).ok().filter(|&index| usize::from(index) < ATTRIBUTES)).flatten().map(|index| (index, value(filter_value)));
    send(handle, ClientMessage::ListGames { filter, allow_full: allow_full != 0 });
}

/// The lobby browser's list (`SK1NET_EVENT_LOBBIES`).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_list_lobbies(handle: *mut Sk1NetClient) {
    send(handle, ClientMessage::ListLobbies);
}

/// Whether a game of the lobby browser's list takes the player now (`SK1NET_EVENT_LOBBY_JOIN`).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_join_lobby(handle: *mut Sk1NetClient, game: u32) {
    send(handle, ClientMessage::JoinLobby { game });
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_busy(handle: *mut Sk1NetClient) {
    send(handle, ClientMessage::Busy);
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_load_done(handle: *mut Sk1NetClient) {
    send(handle, ClientMessage::LoadDone);
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_load_request(handle: *mut Sk1NetClient, number: u32) {
    send(handle, ClientMessage::LoadRequest { number });
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_recipe_request(handle: *mut Sk1NetClient, user_id: u64) {
    send(handle, ClientMessage::RecipeRequest { user_id });
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_game_request(handle: *mut Sk1NetClient, request: u32, request_value: u32) {
    send(handle, ClientMessage::GameRequest { request: u8::try_from(request).unwrap_or(0), value: u8::try_from(request_value).unwrap_or(0) });
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_request_change(handle: *mut Sk1NetClient, challenge_type: u32, challenge_key: u64) {
    send(handle, ClientMessage::RequestChange { challenge_type, challenge_key });
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_reset_attributes(handle: *mut Sk1NetClient, attributes: *const *const c_char) {
    // SAFETY: the game passes the twelve attributes.
    let values = unsafe { items(attributes, ATTRIBUTES as u32) };
    if values.len() == ATTRIBUTES {
        send(handle, ClientMessage::ResetAttributes(std::array::from_fn(|index| value(values[index]))));
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_complete(handle: *mut Sk1NetClient) {
    send(handle, ClientMessage::Complete);
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_results(handle: *mut Sk1NetClient, event_time: f32, score: i32, finish_reason: i32, ranking: i32) {
    send(handle, ClientMessage::Results(GameResult { event_time, score, finish_reason, ranking }));
}

#[unsafe(no_mangle)]
pub extern "C" fn sk1net_broadcast(handle: *mut Sk1NetClient, data: *const c_void, size: u32) {
    // SAFETY: the game passes `size` bytes.
    let data = unsafe { items(data.cast::<u8>(), size) }.to_vec();
    send(handle, ClientMessage::Broadcast(data));
}

/// The player's new name, outside a game; answered with `SK1NET_EVENT_RENAMED`.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_rename(handle: *mut Sk1NetClient, nickname: *const c_char) {
    send(handle, ClientMessage::Rename { nickname: text(nickname) });
}

/// A piece of the running turn-based challenge's script stream, for its other players (`SK1NET_EVENT_SCRIPTED`
/// there); at most `MAX_SCRIPT` bytes, a longer one is not sent.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_script(handle: *mut Sk1NetClient, data: *const c_void, size: u32) {
    // SAFETY: the game passes `size` bytes.
    let data = unsafe { items(data.cast::<u8>(), size) }.to_vec();
    if data.len() <= sk1net::protocol::MAX_SCRIPT {
        send(handle, ClientMessage::Script(data));
    }
}

/// A chat line for the game's members (`SK1NET_EVENT_CHAT` there, here too): one the game's chat prompt makes
/// (`valid_chat`), else nothing is sent (the server drops a connection that sends another).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_chat(handle: *mut Sk1NetClient, line: *const c_char) {
    let line = text(line);
    if sk1net::protocol::valid_chat(&line) {
        send(handle, ClientMessage::Chat(line));
    }
}

/// The host sets one of the game's Challenge Options (`SK1NET_EVENT_CHALLENGE_OPTION` answers, to every member when it
/// changed).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_challenge_option(handle: *mut Sk1NetClient, option: u32, option_value: u32) {
    let (Ok(option), Ok(option_value)) = (u8::try_from(option), u8::try_from(option_value)) else { return };
    send(handle, ClientMessage::ChallengeOption { option, value: option_value });
}

/// The host ends the Spot Battle in play (`SK1NET_EVENT_CHALLENGE_ENDED` to every member).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_end_challenge(handle: *mut Sk1NetClient) {
    send(handle, ClientMessage::EndChallenge);
}

/// This console's tick, which stamps its frames (for the log).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_local_tick(handle: *mut Sk1NetClient) -> u32 {
    client(handle).map_or(0, |client| client.skaters.local_tick())
}

/// One of this console's simulation ticks passed (before its frames are submitted and shown).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_tick(handle: *mut Sk1NetClient) {
    if let Some(client) = client(handle) {
        client.skaters.tick();
    }
}

/// `sk1net_submit_frame`'s flags (`SK1NET_FRAME_`): the local skater plays a challenge round, the
/// other players watch it.
const FRAME_PLAYING: c_int = 1;
const FRAME_WATCHED: c_int = 2;

/// The local skater's ticks of the run being gathered, as the Skate 2 port sends them.
#[derive(Default)]
struct Run {
    frames: Vec<NetFrame>,
    /// The last tick teleported the skater: the tick after it ends a run too.
    last_teleport: bool,
}

impl Run {
    /// Adds the local skater's frame of its tick, with its whole pose; the run to send when it
    /// ends. Each run ends in a sample (the pose, the audio record's floats, the camera): every
    /// `PLAYING_INTERVAL`th tick while the skater plays a challenge round, every `INTERVAL`th
    /// otherwise, and at a teleport and the tick after it. While the other players watch the
    /// skater, every tick of its runs is a sample, the later ones carrying the run's first audio
    /// floats: no restore blends those, so they keep the run's rate and cost next to nothing.
    fn push(&mut self, mut net: NetFrame, flags: c_int) -> Option<Vec<NetFrame>> {
        let plays = flags & FRAME_PLAYING != 0;
        let watched = plays && flags & FRAME_WATCHED != 0;
        let teleport = net.header[FLAGS_WORD] & TELEPORT_FLAG != 0;
        let interval = if plays { PLAYING_INTERVAL } else { INTERVAL };
        let ends = net.tick % interval == 0 || teleport || self.last_teleport;
        self.last_teleport = teleport;
        if !(watched || ends) {
            net.pose = None;
        }
        if watched && let Some(first) = self.frames.first() {
            net.audio_floats.clone_from(&first.audio_floats);
        }
        self.frames.push(net);
        (ends || self.frames.len() == MAX_RUN).then(|| std::mem::take(&mut self.frames))
    }
}

/// The local skater's frame of this tick, with its whole pose and its `SK1NET_FRAME_` flags; a
/// run goes out when it ends ([`Run::push`]).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_submit_frame(handle: *mut Sk1NetClient, frame: *const Sk1NetFrame, flags: c_int) {
    let Some(client) = client(handle) else { return };
    // SAFETY: the game passes a frame, or null.
    let Some(frame) = (unsafe { frame.as_ref() }) else { return };
    let bones = frame.pose_bones.min(length(MAX_BONES));
    // SAFETY: the frame's pose holds `pose_bones` bones of `BONE_LANES` floats.
    let pose = unsafe { items(frame.pose, bones.saturating_mul(length(BONE_LANES))) };
    let net = NetFrame {
        tick: client.skaters.local_tick(),
        header: frame.header,
        pose: Some(pose.chunks_exact(BONE_LANES).map(|bone| std::array::from_fn(|lane| bone[lane])).collect()),
        twist: [0.0; 4],
        // SAFETY: the frame's camera holds the count it gives.
        camera: if frame.camera_count == length(CAMERA_VALUES) { unsafe { items(frame.camera, frame.camera_count) }.to_vec() } else { Vec::new() },
        // SAFETY: the frame's audio record and facts hold the counts they give.
        audio_floats: unsafe { items(frame.audio_floats, frame.audio_float_count.min(length(MAX_VALUES))) }.to_vec(),
        // SAFETY: as above.
        audio_words: unsafe { items(frame.audio_words, frame.audio_word_count.min(length(MAX_VALUES))) }.to_vec(),
        // SAFETY: as above.
        hud: unsafe { items(frame.facts, frame.fact_count.min(length(MAX_HUD_WORDS))) }.to_vec(),
    };
    if let Some(run) = client.run.push(net, flags) {
        client.client.send_tick(Vec::new(), run);
    }
}

/// The remote player `user_id`'s skater at this tick, written to `out`: 1, or 0 while it does not
/// show (no frame yet, or its frames stopped). The pose stays valid until the next call.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_remote_frame(handle: *mut Sk1NetClient, user_id: u64, out: *mut Sk1NetShown) -> c_int {
    let Some(client) = client(handle) else { return 0 };
    if out.is_null() {
        return 0;
    }
    let Some(shown) = client.skaters.show(user_id) else { return 0 };
    client.shown_pose = shown.pose.iter().flatten().copied().collect();
    client.shown_audio_floats = shown.audio_floats;
    client.shown_audio_words = shown.audio_words;
    client.shown_facts = shown.facts;
    let written = Sk1NetShown {
        header: shown.header,
        pose: client.shown_pose.as_ptr(),
        pose_bones: length(shown.pose.len()),
        teleported: u32::from(shown.teleported),
        moment: Wide(shown.moment),
        audio_floats: client.shown_audio_floats.as_ptr(),
        audio_float_count: length(client.shown_audio_floats.len()),
        audio_words: client.shown_audio_words.as_ptr(),
        audio_word_count: length(client.shown_audio_words.len()),
        facts: client.shown_facts.as_ptr(),
        fact_count: length(client.shown_facts.len()),
        repeated: u32::from(shown.repeated),
        camera: shown.camera.unwrap_or([0.0; CAMERA_VALUES]),
        has_camera: u32::from(shown.camera.is_some()),
    };
    // SAFETY: the game passes a shown frame to write.
    unsafe { out.write(written) };
    1
}

/// What this console holds of the remote player `user_id`'s skater (for the log): 1 and its frame
/// count, newest tick and last arrival's local tick, with this console's tick; 0 before its first
/// frame.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_remote_status(handle: *mut Sk1NetClient, user_id: u64, values: *mut u32) -> c_int {
    let Some(client) = client(handle) else { return 0 };
    let Some((frames, newest, arrival)) = client.skaters.status(user_id) else { return 0 };
    // SAFETY: the game passes four values to write, or null.
    if let Some(values) = unsafe { values.as_mut() } {
        let values = std::ptr::from_mut(values);
        for (index, value) in [length(frames), newest, arrival, client.skaters.local_tick()].into_iter().enumerate() {
            // SAFETY: as above.
            unsafe { values.add(index).write(value) };
        }
    }
    1
}

/// The ticks the remote player `user_id`'s skater was held at its newest sample, and the ticks
/// counted, since the last call (for the log).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_remote_held(handle: *mut Sk1NetClient, user_id: u64, held: *mut u32, counted: *mut u32) {
    let Some(client) = client(handle) else { return };
    let (held_ticks, counted_ticks) = client.skaters.take_held(user_id);
    // SAFETY: the game passes two counts to write, or null.
    unsafe {
        if let Some(held) = held.as_mut() {
            *held = held_ticks;
        }
        if let Some(counted) = counted.as_mut() {
            *counted = counted_ticks;
        }
    }
}

/// The runs and the samples of the remote player `user_id`'s skater received since the last call
/// (for the log).
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_remote_received(handle: *mut Sk1NetClient, user_id: u64, runs: *mut u32, samples: *mut u32) {
    let Some(client) = client(handle) else { return };
    let (run_count, sample_count) = client.skaters.take_received(user_id);
    // SAFETY: the game passes two counts to write, or null.
    unsafe {
        if let Some(runs) = runs.as_mut() {
            *runs = run_count;
        }
        if let Some(samples) = samples.as_mut() {
            *samples = sample_count;
        }
    }
}

/// The next event, written to `out`: 1, or 0 when none waits. What it points at stays valid until
/// the next poll on this client.
#[unsafe(no_mangle)]
pub extern "C" fn sk1net_poll(handle: *mut Sk1NetClient, out: *mut Sk1NetEvent) -> c_int {
    let Some(client) = client(handle) else { return 0 };
    if out.is_null() {
        return 0;
    }
    let event = loop {
        if client.pending.is_empty() {
            client.pending.extend(client.client.poll());
        }
        match client.pending.pop_front() {
            None => return 0,
            Some(ClientEvent::Frame { user_id, frame, run_end }) => client.skaters.receive(user_id, *frame, run_end),
            Some(event) => break event,
        }
    };
    match &event {
        ClientEvent::Message(ServerMessage::PlayerLeave { user_id, .. }) => client.skaters.forget(*user_id),
        ClientEvent::Message(ServerMessage::GameLeft { .. }) | ClientEvent::Disconnected(_) => {
            client.skaters.clear();
            client.run = Run::default();
        }
        _ => {}
    }
    client.storage = Storage::default();
    let written = fill(&mut client.storage, event);
    // SAFETY: the game passes an event to write.
    unsafe { out.write(written) };
    1
}

fn empty() -> Sk1NetEvent {
    Sk1NetEvent {
        kind: 0,
        user_id: Wide(0),
        value64: [Wide(0); 2],
        value32: [0; 6],
        attributes: [std::ptr::null(); ATTRIBUTES],
        data: std::ptr::null(),
        data_size: 0,
        players: std::ptr::null(),
        player_count: 0,
        reset_players: [Wide(0); MAX_PLAYERS],
        stats: std::ptr::null(),
        stat_count: 0,
        games: std::ptr::null(),
        game_count: 0,
        lobbies: std::ptr::null(),
        lobby_count: 0,
    }
}

fn length(count: usize) -> u32 {
    u32::try_from(count).unwrap_or(u32::MAX)
}

fn fill(storage: &mut Storage, event: ClientEvent) -> Sk1NetEvent {
    let mut out = empty();
    match event {
        ClientEvent::SignedIn { user_id, server_time } => {
            out.kind = event::SIGNED_IN;
            out.user_id = Wide(user_id);
            out.value64[0] = Wide(server_time);
        }
        ClientEvent::Clock { server_time, rtt } => {
            out.kind = event::CLOCK;
            out.value64[0] = Wide(server_time);
            out.value32[0] = u32::try_from(rtt.as_millis()).unwrap_or(u32::MAX);
        }
        ClientEvent::Disconnected(reason) => {
            out.kind = event::DISCONNECTED;
            let (kind, code, message) = match reason {
                Disconnect::Unreachable => (disconnect::UNREACHABLE, 0, String::new()),
                Disconnect::Refused(code) => (disconnect::REFUSED, u32::from(code), String::new()),
                Disconnect::Closed(code) => (disconnect::CLOSED, u32::from(code), String::new()),
                Disconnect::TimedOut => (disconnect::TIMED_OUT, 0, String::new()),
                Disconnect::Network(message) => (disconnect::NETWORK, 0, message),
            };
            out.value32[0] = kind;
            out.value32[1] = code;
            out.attributes[0] = storage.string(&message);
        }
        // `sk1net_poll` hands frames to the skaters.
        ClientEvent::Frame { .. } => {}
        ClientEvent::Message(message) => fill_message(storage, message, &mut out),
    }
    out
}

fn fill_message(storage: &mut Storage, message: ServerMessage, out: &mut Sk1NetEvent) {
    match message {
        ServerMessage::Welcome { .. } | ServerMessage::Refused { .. } | ServerMessage::Pong { .. } | ServerMessage::RemoteFrames { .. } | ServerMessage::FrameAck { .. } => {}
        ServerMessage::PlayNowResult { result, game } => {
            out.kind = event::PLAY_NOW_RESULT;
            out.value32[0] = u32::from(result);
            out.value32[1] = game;
        }
        ServerMessage::RecipeStored { blob } => {
            out.kind = event::RECIPE_STORED;
            out.value64[0] = Wide(blob);
        }
        ServerMessage::GameJoined { game, attributes, players } => {
            out.kind = event::GAME_JOINED;
            out.value32[0] = game;
            out.attributes = storage.attributes(&attributes);
            storage.players = players
                .iter()
                .map(|player| Sk1NetPlayer { user_id: Wide(player.user_id), name: storage.string(&player.name), participant: u32::from(player.participant), slot: u32::from(player.slot) })
                .collect();
            out.players = storage.players.as_ptr();
            out.player_count = length(storage.players.len());
        }
        ServerMessage::GameJoinFailed { reason } => {
            out.kind = event::GAME_JOIN_FAILED;
            out.value32[0] = u32::from(reason);
        }
        ServerMessage::PlayerJoin(player) => {
            out.kind = event::PLAYER_JOIN;
            out.user_id = Wide(player.user_id);
            let name = storage.string(&player.name);
            storage.players = vec![Sk1NetPlayer { user_id: Wide(player.user_id), name, participant: u32::from(player.participant), slot: u32::from(player.slot) }];
            out.players = storage.players.as_ptr();
            out.player_count = 1;
        }
        ServerMessage::PlayerLeave { user_id, reason } => {
            out.kind = event::PLAYER_LEAVE;
            out.user_id = Wide(user_id);
            out.value32[0] = u32::from(reason);
        }
        ServerMessage::GameLeft { reason } => {
            out.kind = event::GAME_LEFT;
            out.value32[0] = u32::from(reason);
        }
        ServerMessage::Games(games) => {
            out.kind = event::GAMES;
            storage.games = games
                .iter()
                .map(|game| Sk1NetGame {
                    game: game.game,
                    attributes: storage.attributes(&game.attributes),
                    participants: u32::from(game.participants),
                    observers: u32::from(game.observers),
                    max_participants: u32::from(game.max_participants),
                })
                .collect();
            out.games = storage.games.as_ptr();
            out.game_count = length(storage.games.len());
        }
        ServerMessage::Timers { open, lock, max_game, hurry, results_display } => {
            out.kind = event::TIMERS;
            out.value32[..5].copy_from_slice(&[open, lock, max_game, hurry, results_display]);
        }
        ServerMessage::Attributes { attributes, lock_time } => {
            out.kind = event::ATTRIBUTES;
            out.attributes = storage.attributes(&attributes);
            out.value64[0] = Wide(lock_time);
        }
        ServerMessage::LoadRequest { number } => {
            out.kind = event::LOAD_REQUEST;
            out.value32[0] = number;
        }
        ServerMessage::RecipeHead { user_id, size } => {
            out.kind = event::RECIPE_HEAD;
            out.user_id = Wide(user_id);
            out.value32[0] = size;
        }
        ServerMessage::RecipeData { user_id, chunk, data } => {
            out.kind = event::RECIPE_DATA;
            out.user_id = Wide(user_id);
            out.value32[0] = chunk;
            storage.data = data;
            out.data = storage.data.as_ptr();
            out.data_size = length(storage.data.len());
        }
        ServerMessage::Reset { players, kind } => {
            out.kind = event::RESET;
            out.reset_players = players.map(Wide);
            out.value32[0] = u32::from(kind);
        }
        ServerMessage::Change { challenge_type, challenge_key, time, commit } => {
            out.kind = event::CHANGE;
            out.value32[0] = challenge_type;
            out.value32[1] = u32::from(commit);
            out.value64 = [Wide(challenge_key), Wide(time)];
        }
        ServerMessage::AllPlayersComplete => out.kind = event::ALL_PLAYERS_COMPLETE,
        ServerMessage::FinalResults(rows) => {
            out.kind = event::FINAL_RESULTS;
            storage.stats = rows
                .iter()
                .map(|row| Sk1NetStats {
                    user_id: Wide(row.user_id),
                    ranking: i32::from(row.ranking),
                    time: row.time,
                    score: row.score,
                    finish_reason: row.finish_reason,
                    progression_points: row.progression_points,
                })
                .collect();
            out.stats = storage.stats.as_ptr();
            out.stat_count = length(storage.stats.len());
        }
        ServerMessage::ExitPostChallenge => out.kind = event::EXIT_POST_CHALLENGE,
        ServerMessage::GameRequest { request, value } => {
            out.kind = event::GAME_REQUEST;
            out.value32[0] = u32::from(request);
            out.value32[1] = u32::from(value);
        }
        ServerMessage::Broadcasted { from, data } => {
            out.kind = event::BROADCASTED;
            out.user_id = Wide(from);
            storage.data = data;
            out.data = storage.data.as_ptr();
            out.data_size = length(storage.data.len());
        }
        ServerMessage::Renamed { nickname, accepted } => {
            out.kind = event::RENAMED;
            out.value32[0] = u32::from(accepted);
            out.attributes[0] = storage.string(&nickname);
        }
        ServerMessage::Scripted { from, data } => {
            out.kind = event::SCRIPTED;
            out.user_id = Wide(from);
            storage.data = data;
            out.data = storage.data.as_ptr();
            out.data_size = length(storage.data.len());
        }
        ServerMessage::ChatEnabled => out.kind = event::CHAT_ENABLED,
        ServerMessage::Chat { user_id, text } => {
            out.kind = event::CHAT;
            out.user_id = Wide(user_id);
            out.attributes[0] = storage.string(&text);
        }
        ServerMessage::ChallengeOption { option, value, announce } => {
            out.kind = event::CHALLENGE_OPTION;
            out.value32[0] = u32::from(option);
            out.value32[1] = u32::from(value);
            out.value32[2] = u32::from(announce);
        }
        ServerMessage::ChallengeEnded => out.kind = event::CHALLENGE_ENDED,
        ServerMessage::Lobbies(lobbies) => {
            out.kind = event::LOBBIES;
            storage.lobbies = lobbies
                .iter()
                .map(|lobby| Sk1NetLobby {
                    game: lobby.game,
                    challenge_type: storage.string(&lobby.challenge_type),
                    challenge_key: storage.string(&lobby.challenge_key),
                    max_players: u32::from(lobby.max_players),
                    phase: u32::from(lobby.phase),
                    names: std::array::from_fn(|index| lobby.players.get(index).map_or(std::ptr::null(), |name| storage.string(name))),
                    player_count: length(lobby.players.len()),
                })
                .collect();
            out.lobbies = storage.lobbies.as_ptr();
            out.lobby_count = length(storage.lobbies.len());
        }
        ServerMessage::LobbyJoin { game, result } => {
            out.kind = event::LOBBY_JOIN;
            out.value32[0] = game;
            out.value32[1] = u32::from(result);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn frame(tick: u32, audio: f32) -> NetFrame {
        NetFrame {
            tick,
            header: [0; HEADER_WORDS],
            pose: Some(vec![[1.0; BONE_LANES]]),
            twist: [0.0; 4],
            camera: vec![0.0; CAMERA_VALUES],
            audio_floats: vec![audio],
            audio_words: Vec::new(),
            hud: Vec::new(),
        }
    }

    /// Each run sent over `ticks` with these flags (the flags of tick `t` from `flags(t)`): its
    /// ticks, and which of them carry the pose.
    fn runs(ticks: std::ops::Range<u32>, flags: impl Fn(u32) -> c_int) -> Vec<Vec<(u32, bool)>> {
        let mut run = Run::default();
        ticks
            .filter_map(|tick| run.push(frame(tick, tick as f32), flags(tick)))
            .map(|sent| sent.iter().map(|frame| (frame.tick, frame.pose.is_some())).collect())
            .collect()
    }

    #[test]
    fn a_skater_out_of_a_round_sends_runs_of_three_ticks_ending_in_a_sample() {
        assert_eq!(runs(1..10, |_| 0), vec![vec![(1, false), (2, false), (3, true)], vec![(4, false), (5, false), (6, true)], vec![(7, false), (8, false), (9, true)]]);
    }

    #[test]
    fn a_skater_playing_a_round_sends_runs_of_two_ticks() {
        assert_eq!(runs(1..7, |_| FRAME_PLAYING), vec![vec![(1, false), (2, true)], vec![(3, false), (4, true)], vec![(5, false), (6, true)]]);
    }

    #[test]
    fn a_watched_skater_sends_a_sample_every_tick() {
        let flags = FRAME_PLAYING | FRAME_WATCHED;
        assert_eq!(runs(1..5, |_| flags), vec![vec![(1, true), (2, true)], vec![(3, true), (4, true)]]);
        // Watched only counts while it plays the round.
        assert_eq!(runs(1..4, |_| FRAME_WATCHED), runs(1..4, |_| 0));
    }

    #[test]
    fn a_watched_skaters_later_samples_carry_the_runs_first_audio_floats() {
        let mut run = Run::default();
        let flags = FRAME_PLAYING | FRAME_WATCHED;
        assert!(run.push(frame(3, 3.0), flags).is_none());
        let sent = run.push(frame(4, 4.0), flags).expect("tick 4 ends a run of 2");
        assert_eq!(sent.iter().map(|frame| frame.audio_floats[0]).collect::<Vec<_>>(), vec![3.0, 3.0]);
    }

    #[test]
    fn a_teleport_ends_a_run_and_so_does_the_tick_after_it() {
        // The header's teleport bit (`Data::wasteleported`) on tick 4.
        let mut run = Run::default();
        let sent: Vec<Vec<(u32, bool)>> = (1..10)
            .filter_map(|tick| {
                let mut net = frame(tick, 0.0);
                if tick == 4 {
                    net.header[FLAGS_WORD] |= TELEPORT_FLAG;
                }
                run.push(net, 0)
            })
            .map(|sent| sent.iter().map(|frame| (frame.tick, frame.pose.is_some())).collect())
            .collect();
        assert_eq!(sent, vec![vec![(1, false), (2, false), (3, true)], vec![(4, true)], vec![(5, true)], vec![(6, true)], vec![(7, false), (8, false), (9, true)]]);
    }

    #[test]
    fn a_watched_run_without_an_end_goes_out_at_the_longest_run() {
        // A tick count that never meets the interval (ticks skipped) still sends every MAX_RUN ticks.
        let mut run = Run::default();
        let sent: Vec<usize> = (0..20).filter_map(|i| run.push(frame(2 * i + 1, 0.0), FRAME_PLAYING | FRAME_WATCHED)).map(|sent| sent.len()).collect();
        assert_eq!(sent, vec![MAX_RUN, MAX_RUN]);
    }
}
