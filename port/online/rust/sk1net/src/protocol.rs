//! The online protocol's messages. The game half carries Skate 1's `Sk8::Net` messages between a
//! game and the server, which stands in for EA's reset server ("RB"), the dedicated host every
//! Skate 1 online game ran on: what the game sends to `kSendToGameHost` (-2) and what it hears from
//! there. Matchmaking stands in for Plasma Play Now (`Sk8::Net::PlayNowManager`), and the replay
//! frames replace the lockstep's `Message_GameSync`.

use crate::codec::{DecodeError, DecodeResult, Reader, Writer};
use crate::frames::{EncodedRun, MAX_RUN};
use crate::hardware::{self, HardwareId};
use std::time::Duration;

/// How long a participant of a challenge in play may send neither a replay frame nor `Busy`
/// before the server takes it out of the game (`leave::KICKED_FOR_INACTIVITY`).
pub const INACTIVITY: Duration = Duration::from_secs(10);
/// The same for a member no challenge waits on (lobby skate, a load, the results).
pub const IDLE_INACTIVITY: Duration = Duration::from_secs(60);

/// The most skaters a game holds (`Sk8::Net::MAX_GAME_PLAYERS`); S.K.A.T.E. games take four
/// (`StateOnlinePlayNow::BuildFilters`).
pub const MAX_PLAYERS: usize = 6;
/// The longest nickname in bytes on the wire.
pub const MAX_NAME: usize = 64;
/// The longest recipe a player uploads.
pub const MAX_RECIPE: usize = 128 * 1024;
/// The bytes of a `Message_GameRecipeData`'s chunk (`StateOnlineRecipe`'s `kRecipeChunkSize`).
pub const RECIPE_CHUNK: usize = 1024;
/// The game's attributes (`Sk8::Net::Attribute_Count`).
pub const ATTRIBUTES: usize = 12;
/// The longest attribute value (`MAX_ATTRIBUTE_VALUE_SIZE`, with its terminator).
pub const MAX_ATTRIBUTE_VALUE: usize = 63;
/// The most filters and preferences of one search, and labels of one preference.
pub const MAX_FILTERS: usize = 16;
pub const MAX_LABELS: usize = 32;
/// The most games one listing carries.
pub const MAX_GAMES: usize = 64;
/// The largest native message one `Broadcast` carries: the game's send buffer
/// (`OutboundMessageQueue`'s `sSendWriteBuffer`).
pub const MAX_BROADCAST: usize = 1199;
/// The largest piece of a turn-based challenge's script stream one `Script` carries (PC: one tick's deliveries and
/// answers, or one skater event).
pub const MAX_SCRIPT: usize = 4096;

/// The longest nickname, in characters: where the game's name prompt stops (the Skate 2 port's rule).
pub const NICKNAME_CHARACTERS: usize = 16;

/// Whether a nickname may hold the character: a letter, a digit, a space, `-`, `_` or `'` (the Skate 2 port's rule).
#[must_use]
pub const fn nickname_character(character: char) -> bool {
    character.is_ascii_alphanumeric() || matches!(character, ' ' | '-' | '_' | '\'')
}

/// Whether a nickname is one the game's prompt makes: 1 to 16 [`nickname_character`]s, at least one a
/// letter or a digit, no space at either end (the game trims what was typed). The server drops a
/// connection that signs in with any other.
#[must_use]
pub fn valid_nickname(nickname: &str) -> bool {
    (1..=NICKNAME_CHARACTERS).contains(&nickname.len())
        && nickname.trim() == nickname
        && nickname.chars().all(nickname_character)
        && nickname.chars().any(|character| character.is_ascii_alphanumeric())
}

/// The longest chat line, in characters: where the game's chat prompt stops (PC port addition).
pub const CHAT_CHARACTERS: usize = 200;

/// Whether a chat line is one the game's chat prompt sends: 1 to 200 printable ASCII
/// characters or spaces, none at either end (the game trims what was typed). The server drops a
/// connection that sends any other.
#[must_use]
pub fn valid_chat(text: &str) -> bool {
    (1..=CHAT_CHARACTERS).contains(&text.len()) && text.trim() == text && text.bytes().all(|byte| byte.is_ascii_graphic() || byte == b' ')
}

/// `Sk8::Net::AttributeType`: the index of each game attribute.
pub mod attribute {
    pub const GAME_VERSION: usize = 0;
    pub const GAME_MODE: usize = 1;
    pub const CHALLENGE_TYPE: usize = 2;
    pub const CHALLENGE_KEY: usize = 3;
    pub const SKILL_RACE: usize = 4;
    pub const SKILL_TRICK: usize = 5;
    pub const PING_SITE: usize = 6;
    pub const IS_PRIVATE: usize = 7;
    pub const MAX_PLAYERS: usize = 8;
    pub const ACCEPT_OBSERVERS: usize = 9;
    pub const IS_RANKED: usize = 10;
    pub const TOP_RANKED: usize = 11;
}

/// `Sk8::Net::GetChallengeName`: the values of `challenge_type` the server tells apart.
pub mod challenge {
    pub const SKATE: &str = "SKATE";
    pub const OWN_THE_SPOT: &str = "OwnTheSpot";
    pub const ONLINE_FREE_SKATE: &str = "OnlineFreeSkate";
}

/// PC: the host's Challenge Options (`ClientMessage::ChallengeOption`, `ServerMessage::ChallengeOption`).
pub mod challenge_option {
    /// A Spot Battle without a last round (value 1 on, 0 off); the host ends it (`ClientMessage::EndChallenge`).
    pub const INFINITE_ROUNDS: u8 = 1;
}

/// `Sk8::Net::RequestType` of `Message_GameRequest`.
pub mod request {
    pub const START_GAME: u8 = 1;
    pub const CLOSE_GAME_FOR_JOIN: u8 = 2;
    pub const OPEN_GAME_FOR_JOIN: u8 = 3;
    pub const OPEN_PRIVATE_GAME_TO_PUBLIC: u8 = 6;
    pub const KICK_PLAYER: u8 = 7;
    pub const PAUSE: u8 = 8;
    pub const HEARTBEAT: u8 = 10;
    pub const EDIT_REPLAY: u8 = 11;
}

/// `Sk8::Net::ResetType` of `Message_GameReset`.
pub mod reset {
    pub const LOBBY_SKATE: u8 = 0;
    pub const CHALLENGE: u8 = 1;
}

/// `Sk8::Net::PlayNowType`: how a search looks for a game.
pub mod search {
    /// `PNT_CreateGame`: a game of this player alone, at the search's attributes.
    pub const CREATE_GAME: u8 = 0;
    /// `PNT_FindExistingGame`: a game already played.
    pub const FIND_EXISTING_GAME: u8 = 1;
    /// `PNT_FindServer`: a free reset server for a pool of players. The server has no pools: every
    /// such search finds no server, and the game goes on to create one.
    pub const FIND_SERVER: u8 = 2;
}

/// What became of a search (`Sk8::Net::PlayNowResult`).
pub mod play_now {
    pub const SUCCESS: u8 = 0;
    pub const NO_MATCH: u8 = 1;
    pub const NO_SERVER: u8 = 2;
    pub const CANCELED: u8 = 3;
}

/// Why a join failed (`OE_GameJoinFailed`).
pub mod join {
    pub const NO_GAME: u8 = 1;
    pub const FULL: u8 = 2;
    pub const PRIVATE: u8 = 3;
    /// The game's challenge is played: it takes players again once it is over.
    pub const PLAYING: u8 = 4;
}

/// What a game of the lobby browser's list is at (`LobbyInfo::phase`, PC).
pub mod lobby_phase {
    /// A free skate: neither.
    pub const NONE: u8 = 0;
    /// Lobby skate before the challenge.
    pub const PRE_GAME: u8 = 1;
    /// The challenge, its results or the pick of the next one.
    pub const IN_GAME: u8 = 2;
}

/// The answer to `ClientMessage::JoinLobby` (PC).
pub mod lobby_join {
    /// The game takes the player now: it joins with `JoinGame`.
    pub const READY: u8 = 0;
    pub const FULL: u8 = 1;
    /// The game ended, or takes the player no more.
    pub const GONE: u8 = 2;
    /// The challenge is played: the game takes the player once it is over.
    pub const PLAYING: u8 = 3;
}

/// Why a player left a game, or its connection ended.
pub mod leave {
    pub const QUIT: u8 = 0;
    pub const LOST_CONNECTION: u8 = 1;
    pub const KICKED_BY_HOST: u8 = 4;
    pub const KICKED_FOR_INACTIVITY: u8 = 5;
    pub const KICKED_FOR_HOST_REQUEST: u8 = 6;
    pub const KICKED_FOR_NICKNAME: u8 = 7;
    pub const KICKED_BEFORE_SIGN_IN: u8 = 8;
    /// Sent a chat line the game's chat prompt cannot make.
    pub const KICKED_FOR_CHAT: u8 = 9;
    pub const KICKED_FOR_FLOOD: u8 = 10;
    pub const KICKED_FOR_IDLE: u8 = 11;
}

/// Why the server refused a client.
pub mod refuse {
    /// Another protocol version.
    pub const VERSION: u8 = 1;
    pub const FULL: u8 = 2;
    /// Another build of the game: the player has to update.
    pub const BUILD: u8 = 4;
}

/// The game's attributes, by [`attribute`] index, as the game reads and writes them: text.
pub type Attributes = [String; ATTRIBUTES];

fn write_attributes(w: &mut Writer, attributes: &Attributes) {
    for value in attributes {
        w.string(value);
    }
}

fn read_attributes(r: &mut Reader<'_>) -> DecodeResult<Attributes> {
    let mut attributes: Attributes = Default::default();
    for value in &mut attributes {
        *value = r.string(MAX_ATTRIBUTE_VALUE)?;
    }
    Ok(attributes)
}

/// A string preference of a search (`IPlayNowStringPreference`): the value this player
/// advertises, its weight, and the row of the fit table for that value: each label and how well a
/// game whose attribute holds it fits (below 0: not at all).
#[derive(Clone, Debug, PartialEq)]
pub struct Preference {
    pub attribute: u8,
    pub value: String,
    pub weight: u32,
    pub fits: Vec<(String, f32)>,
}

/// A search (`InputEvent_PlayNow` as `PlayNowManager` turns it into Play Now options).
#[derive(Clone, Debug, PartialEq)]
pub struct PlayNow {
    /// [`search`].
    pub kind: u8,
    /// The attributes a game must hold exactly (`IPlayNowFilter`).
    pub filters: Vec<(u8, String)>,
    pub preferences: Vec<Preference>,
    /// The integer preferences (`IPlayNowIntegerPreference`): the attribute and its value.
    pub numbers: Vec<(u8, i32)>,
    /// The players a game made by the search takes.
    pub max_players: u8,
}

impl PlayNow {
    fn write(&self, w: &mut Writer) {
        w.u8(self.kind);
        w.varint(count(self.filters.len()));
        for (attribute, value) in &self.filters {
            w.u8(*attribute);
            w.string(value);
        }
        w.varint(count(self.preferences.len()));
        for preference in &self.preferences {
            w.u8(preference.attribute);
            w.string(&preference.value);
            w.u32(preference.weight);
            w.varint(count(preference.fits.len()));
            for (label, fit) in &preference.fits {
                w.string(label);
                w.f32(*fit);
            }
        }
        w.varint(count(self.numbers.len()));
        for (attribute, value) in &self.numbers {
            w.u8(*attribute);
            w.signed(i64::from(*value));
        }
        w.u8(self.max_players);
    }

    fn read(r: &mut Reader<'_>) -> DecodeResult<Self> {
        let kind = r.u8()?;
        if kind > search::FIND_SERVER {
            return Err(DecodeError("search kind"));
        }
        let filters = (0..bounded(r.varint()?, MAX_FILTERS)?).map(|_| Ok((read_attribute(r)?, r.string(MAX_ATTRIBUTE_VALUE)?))).collect::<DecodeResult<_>>()?;
        let preferences = (0..bounded(r.varint()?, MAX_FILTERS)?)
            .map(|_| {
                let attribute = read_attribute(r)?;
                let value = r.string(MAX_ATTRIBUTE_VALUE)?;
                let weight = r.u32()?;
                let fits = (0..bounded(r.varint()?, MAX_LABELS)?).map(|_| Ok((r.string(MAX_ATTRIBUTE_VALUE)?, r.f32()?))).collect::<DecodeResult<_>>()?;
                Ok(Preference { attribute, value, weight, fits })
            })
            .collect::<DecodeResult<_>>()?;
        let numbers = (0..bounded(r.varint()?, MAX_FILTERS)?)
            .map(|_| Ok((read_attribute(r)?, i32::try_from(r.signed()?).map_err(|_| DecodeError("preference value"))?)))
            .collect::<DecodeResult<_>>()?;
        let max_players = r.u8()?;
        Ok(Self { kind, filters, preferences, numbers, max_players })
    }
}

fn read_attribute(r: &mut Reader<'_>) -> DecodeResult<u8> {
    let attribute = r.u8()?;
    if usize::from(attribute) < ATTRIBUTES { Ok(attribute) } else { Err(DecodeError("attribute out of range")) }
}

/// One player of a game, in join order: its user id, nickname, whether it skates (a participant)
/// or watches (an observer), and its slot for the replay frames.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct PlayerInfo {
    pub user_id: u64,
    pub name: String,
    pub participant: bool,
    pub slot: u8,
}

impl PlayerInfo {
    fn write(&self, w: &mut Writer) {
        w.u64(self.user_id);
        w.string(&self.name);
        w.bool(self.participant);
        w.u8(self.slot);
    }

    fn read(r: &mut Reader<'_>) -> DecodeResult<Self> {
        Ok(Self { user_id: r.u64()?, name: r.string(MAX_NAME)?, participant: r.bool()?, slot: read_slot(r)? })
    }
}

/// `Message_GameResults`: a player's results (`StateOnlineGame::ReportLocalPlayerResults`).
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct GameResult {
    pub event_time: f32,
    pub score: i32,
    /// `eFinishReason`.
    pub finish_reason: i32,
    pub ranking: i32,
}

impl GameResult {
    fn write(&self, w: &mut Writer) {
        w.f32(self.event_time);
        w.signed(i64::from(self.score));
        w.signed(i64::from(self.finish_reason));
        w.signed(i64::from(self.ranking));
    }

    fn read(r: &mut Reader<'_>) -> DecodeResult<Self> {
        let value = |r: &mut Reader<'_>| i32::try_from(r.signed()?).map_err(|_| DecodeError("result value"));
        Ok(Self { event_time: r.f32()?, score: value(r)?, finish_reason: value(r)?, ranking: value(r)? })
    }
}

/// A row of `Message_GameFinalResults` (`Sk8::Net::PlayerStats`).
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct PlayerStats {
    pub user_id: u64,
    pub ranking: i16,
    pub time: f32,
    pub score: u32,
    pub finish_reason: u32,
    pub progression_points: u32,
}

/// A game as a listing shows it (`Fesl::GameBrowserGame`): its id, attributes and players.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct GameInfo {
    pub game: u32,
    pub attributes: Attributes,
    pub participants: u8,
    pub observers: u8,
    pub max_participants: u8,
}

/// A game of the lobby browser's list (PC): what it plays, what it is at ([`lobby_phase`]) and the names of its
/// players in slot order.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct LobbyInfo {
    pub game: u32,
    /// The challenge type and key as the game's attributes hold them.
    pub challenge_type: String,
    pub challenge_key: String,
    pub max_players: u8,
    pub phase: u8,
    pub players: Vec<String>,
}

impl LobbyInfo {
    fn write(&self, w: &mut Writer) {
        w.u32(self.game);
        w.string(&self.challenge_type);
        w.string(&self.challenge_key);
        w.u8(self.max_players);
        w.u8(self.phase);
        w.varint(count(self.players.len()));
        for name in &self.players {
            w.string(name);
        }
    }

    fn read(r: &mut Reader<'_>) -> DecodeResult<Self> {
        let (game, challenge_type, challenge_key) = (r.u32()?, r.string(MAX_ATTRIBUTE_VALUE)?, r.string(MAX_ATTRIBUTE_VALUE)?);
        let (max_players, phase) = (r.u8()?, r.u8()?);
        let players = (0..bounded(r.varint()?, MAX_PLAYERS)?).map(|_| r.string(MAX_NAME)).collect::<DecodeResult<_>>()?;
        Ok(Self { game, challenge_type, challenge_key, max_players, phase, players })
    }
}

#[derive(Clone, Debug, PartialEq)]
pub enum ClientMessage {
    /// Sign-in: the player's nickname and build, and its machine's hardware IDs (PC, `crate::hardware`), at most
    /// `hardware::MAX_IDS`.
    Hello { nickname: String, game_version: String, hardware: Vec<HardwareId> },
    PlayNow(PlayNow),
    /// `IE_CancelPlayNow`.
    CancelPlayNow,
    /// `IE_JoinGame`: a game a search found or a listing showed, as a skater or a watcher.
    JoinGame { game: u32, participant: bool },
    /// `IE_LeaveGame`.
    LeaveGame,
    /// The player's recipe, uploaded as a game is joined (`Transaction_PostContentBlob` of
    /// `StateOnlineRecipe::AddBlob`).
    StoreRecipe(Vec<u8>),
    /// `IE_EnumGames`: the games whose attribute holds the value (or every game), full ones too or
    /// not.
    ListGames { filter: Option<(u8, String)>, allow_full: bool },
    Ping { time: u64 },
    /// A run of the player's replay frames.
    Frames(EncodedRun),
    /// The newest frames received of each other player: slot, latest tick, mask.
    FrameAcks(Vec<(u8, u32, u32)>),
    /// The player is in the game but has no replay frame to send (loading, paused).
    Busy,
    /// `Message_GameLoadDone`: the game's world is loaded.
    LoadDone,
    /// `Message_GameLoadRequest`: the recipes of the load sequence are loaded.
    LoadRequest { number: u32 },
    /// `Message_GameRecipeRequest`.
    RecipeRequest { user_id: u64 },
    /// `Message_GameRequest`.
    GameRequest { request: u8, value: u8 },
    /// `Message_GameRequestChange`: the host changes the challenge.
    RequestChange { challenge_type: u32, challenge_key: u64 },
    /// `Message_GameResetAttributes`: the host's next challenge.
    ResetAttributes(Attributes),
    /// `Message_GameComplete`.
    Complete,
    /// `Message_GameResults`.
    Results(GameResult),
    /// `Message_Broadcast`: a native message for every other member of the game, packed as the
    /// game packs it.
    Broadcast(Vec<u8>),
    /// The player's new name (PC: the Online page's ONLINE NAME), outside a game.
    Rename { nickname: String },
    /// PC: a piece of the script stream of a turn-based challenge (S.K.A.T.E.), for the other players of the
    /// challenge (`port/online/game/turns.cpp`).
    Script(Vec<u8>),
    /// PC: a chat line typed in the game (T, `port/online/game/chat.cpp`). The server relays it to the game's
    /// members once the player's skater is in the game's world (`ChatEnabled`).
    Chat(String),
    /// PC: the host sets one of the game's Challenge Options ([`challenge_option`]), in lobby skate.
    ChallengeOption { option: u8, value: u8 },
    /// PC: the host ends the Spot Battle in play.
    EndChallenge,
    /// PC: the lobby browser asks for the public games (`ServerMessage::Lobbies`).
    ListLobbies,
    /// PC: whether a game of the lobby browser's list takes the player now (`ServerMessage::LobbyJoin`).
    JoinLobby { game: u32 },
}

#[derive(Clone, Debug, PartialEq)]
pub enum ServerMessage {
    /// Signed in: the player's user id and the server's clock (seconds since 1970).
    Welcome { user_id: u64, time: u64 },
    Refused { reason: u8 },
    /// A search's end: [`play_now`], and the game it found or made.
    PlayNowResult { result: u8, game: u32 },
    /// The recipe is stored, as the blob it is.
    RecipeStored { blob: u64 },
    /// The game a player joined: its id, attributes and players in join order.
    GameJoined { game: u32, attributes: Attributes, players: Vec<PlayerInfo> },
    /// [`join`].
    GameJoinFailed { reason: u8 },
    PlayerJoin(PlayerInfo),
    PlayerLeave { user_id: u64, reason: u8 },
    /// The player left the game, or was taken out of it ([`leave`]).
    GameLeft { reason: u8 },
    Games(Vec<GameInfo>),
    Pong { time: u64, server_time: u64 },
    RemoteFrames { slot: u8, run: EncodedRun },
    /// The newest frames the server received of this player's own.
    FrameAck { latest: u32, mask: u32 },
    /// `Message_GameTimersData`, in seconds.
    Timers { open: u32, lock: u32, max_game: u32, hurry: u32, results_display: u32 },
    /// `Message_GameAttributes`: the attributes and when the room locks (server seconds, 0 for
    /// none).
    Attributes { attributes: Attributes, lock_time: u64 },
    /// `Message_GameLoadRequest`: a new load sequence.
    LoadRequest { number: u32 },
    /// `Message_GameRecipeHead`: a player's recipe follows in [`RECIPE_CHUNK`] chunks (none when
    /// `size` is 0: the default skater).
    RecipeHead { user_id: u64, size: u32 },
    /// `Message_GameRecipeData`.
    RecipeData { user_id: u64, chunk: u32, data: Vec<u8> },
    /// `Message_GameReset`: the players by player index (0 for none) and the reset type.
    Reset { players: [u64; MAX_PLAYERS], kind: u8 },
    /// `Message_GameChange`: the change and when it happens (server seconds); `commit` is the
    /// change itself (`mChange`), else its announcement.
    Change { challenge_type: u32, challenge_key: u64, time: u64, commit: bool },
    AllPlayersComplete,
    FinalResults(Vec<PlayerStats>),
    ExitPostChallenge,
    /// `Message_GameRequest` from the reset server.
    GameRequest { request: u8, value: u8 },
    /// `Message_Broadcasted`: another member's native message.
    Broadcasted { from: u64, data: Vec<u8> },
    /// The answer to a rename: the name now in effect, and whether it is the one asked for (not in a game, not a
    /// word of the server's list).
    Renamed { nickname: String, accepted: bool },
    /// PC: another player's piece of a turn-based challenge's script stream.
    Scripted { from: u64, data: Vec<u8> },
    /// PC: the server holds this player's first replay frame of the game (its skater is in the game's world): its
    /// chat lines go out now.
    ChatEnabled,
    /// PC: a member's chat line, to every member of its game, the sender too.
    Chat { user_id: u64, text: String },
    /// PC: one of the game's Challenge Options ([`challenge_option`]) and its value: `announce` when the host has just
    /// changed it (every member's game says so), else the value a joining player finds or the answer to a request that
    /// changed nothing.
    ChallengeOption { option: u8, value: u8, announce: bool },
    /// PC: the host ended the Spot Battle in play: every participant's game ends it at one point of its script stream.
    ChallengeEnded,
    /// PC: the public games, the fullest first and the full ones last.
    Lobbies(Vec<LobbyInfo>),
    /// PC: the answer to `ClientMessage::JoinLobby` ([`lobby_join`]).
    LobbyJoin { game: u32, result: u8 },
}

fn count(length: usize) -> u64 {
    u64::try_from(length).unwrap_or(u64::MAX)
}

fn bounded(count: u64, max: usize) -> DecodeResult<usize> {
    usize::try_from(count).ok().filter(|&count| count <= max).ok_or(DecodeError("count out of range"))
}

fn read_slot(r: &mut Reader<'_>) -> DecodeResult<u8> {
    let slot = r.u8()?;
    if usize::from(slot) < MAX_PLAYERS { Ok(slot) } else { Err(DecodeError("slot out of range")) }
}

/// A run: its first tick and length, the frames it is coded against as their distance back from
/// that tick (0 for none), then its payload to the end of the message.
fn write_run(w: &mut Writer, run: &EncodedRun) {
    w.varint(u64::from(run.tick));
    w.u8(run.count);
    for reference in [run.frame, run.frame_before, run.sample, run.sample_before] {
        w.varint(reference.map_or(0, |reference| u64::from(run.tick.wrapping_sub(reference))));
    }
    w.raw(&run.payload);
}

fn read_run(r: &mut Reader<'_>) -> DecodeResult<EncodedRun> {
    let tick = r.varint_u32()?;
    let count = r.u8()?;
    if count == 0 || usize::from(count) > MAX_RUN {
        return Err(DecodeError("run length"));
    }
    let mut reference = || -> DecodeResult<Option<u32>> {
        let distance = r.varint_u32()?;
        Ok((distance != 0).then(|| tick.wrapping_sub(distance)))
    };
    let frame = reference()?;
    let frame_before = reference()?;
    let sample = reference()?;
    let sample_before = reference()?;
    let payload = r.raw(r.remaining())?.to_vec();
    Ok(EncodedRun { tick, count, frame, frame_before, sample, sample_before, payload })
}

impl ClientMessage {
    #[must_use]
    pub fn encode(&self) -> Vec<u8> {
        let mut w = Writer::new();
        match self {
            Self::Hello { nickname, game_version, hardware } => {
                w.u8(0);
                w.string(nickname);
                w.string(game_version);
                w.varint(hardware.len() as u64);
                for id in hardware {
                    w.u8(id.kind);
                    w.raw(&id.digest);
                }
            }
            Self::PlayNow(play) => {
                w.u8(1);
                play.write(&mut w);
            }
            Self::CancelPlayNow => w.u8(2),
            Self::JoinGame { game, participant } => {
                w.u8(3);
                w.u32(*game);
                w.bool(*participant);
            }
            Self::LeaveGame => w.u8(4),
            Self::StoreRecipe(data) => {
                w.u8(5);
                w.bytes(data);
            }
            Self::ListGames { filter, allow_full } => {
                w.u8(6);
                w.bool(filter.is_some());
                if let Some((attribute, value)) = filter {
                    w.u8(*attribute);
                    w.string(value);
                }
                w.bool(*allow_full);
            }
            Self::Ping { time } => {
                w.u8(7);
                w.u64(*time);
            }
            Self::Frames(run) => {
                w.u8(8);
                write_run(&mut w, run);
            }
            Self::FrameAcks(acks) => {
                w.u8(9);
                w.varint(count(acks.len()));
                for &(slot, latest, mask) in acks {
                    w.u8(slot);
                    w.u32(latest);
                    w.u32(mask);
                }
            }
            Self::Busy => w.u8(10),
            Self::LoadDone => w.u8(16),
            Self::LoadRequest { number } => {
                w.u8(17);
                w.u32(*number);
            }
            Self::RecipeRequest { user_id } => {
                w.u8(18);
                w.u64(*user_id);
            }
            Self::GameRequest { request, value } => {
                w.u8(19);
                w.u8(*request);
                w.u8(*value);
            }
            Self::RequestChange { challenge_type, challenge_key } => {
                w.u8(20);
                w.u32(*challenge_type);
                w.u64(*challenge_key);
            }
            Self::ResetAttributes(attributes) => {
                w.u8(21);
                write_attributes(&mut w, attributes);
            }
            Self::Complete => w.u8(22),
            Self::Results(result) => {
                w.u8(23);
                result.write(&mut w);
            }
            Self::Broadcast(data) => {
                w.u8(24);
                w.bytes(data);
            }
            Self::Rename { nickname } => {
                w.u8(25);
                w.string(nickname);
            }
            Self::Script(data) => {
                w.u8(26);
                w.bytes(data);
            }
            Self::Chat(text) => {
                w.u8(27);
                w.string(text);
            }
            Self::ChallengeOption { option, value } => {
                w.u8(28);
                w.u8(*option);
                w.u8(*value);
            }
            Self::EndChallenge => w.u8(29),
            Self::ListLobbies => w.u8(30),
            Self::JoinLobby { game } => {
                w.u8(31);
                w.u32(*game);
            }
        }
        w.into_vec()
    }

    /// # Errors
    /// A message the game does not send.
    pub fn decode(bytes: &[u8]) -> DecodeResult<Self> {
        let mut r = Reader::new(bytes);
        let message = match r.u8()? {
            0 => {
                let (nickname, game_version) = (r.string(MAX_NAME)?, r.string(MAX_NAME)?);
                let count = r.len(hardware::MAX_IDS)?;
                let hardware = (0..count)
                    .map(|_| {
                        let kind = r.u8()?;
                        let digest = <[u8; hardware::DIGEST_BYTES]>::try_from(r.raw(hardware::DIGEST_BYTES)?).map_err(|_| DecodeError("hardware id"))?;
                        Ok(HardwareId { kind, digest })
                    })
                    .collect::<DecodeResult<_>>()?;
                Self::Hello { nickname, game_version, hardware }
            }
            1 => Self::PlayNow(PlayNow::read(&mut r)?),
            2 => Self::CancelPlayNow,
            3 => Self::JoinGame { game: r.u32()?, participant: r.bool()? },
            4 => Self::LeaveGame,
            5 => Self::StoreRecipe(r.bytes(MAX_RECIPE)?.to_vec()),
            6 => {
                let filter = if r.bool()? { Some((read_attribute(&mut r)?, r.string(MAX_ATTRIBUTE_VALUE)?)) } else { None };
                Self::ListGames { filter, allow_full: r.bool()? }
            }
            7 => Self::Ping { time: r.u64()? },
            8 => Self::Frames(read_run(&mut r)?),
            9 => {
                let acks = (0..bounded(r.varint()?, MAX_PLAYERS)?).map(|_| Ok((read_slot(&mut r)?, r.u32()?, r.u32()?))).collect::<DecodeResult<_>>()?;
                Self::FrameAcks(acks)
            }
            10 => Self::Busy,
            16 => Self::LoadDone,
            17 => Self::LoadRequest { number: r.u32()? },
            18 => Self::RecipeRequest { user_id: r.u64()? },
            19 => Self::GameRequest { request: r.u8()?, value: r.u8()? },
            20 => Self::RequestChange { challenge_type: r.u32()?, challenge_key: r.u64()? },
            21 => Self::ResetAttributes(read_attributes(&mut r)?),
            22 => Self::Complete,
            23 => Self::Results(GameResult::read(&mut r)?),
            24 => Self::Broadcast(r.bytes(MAX_BROADCAST)?.to_vec()),
            25 => Self::Rename { nickname: r.string(MAX_NAME)? },
            26 => Self::Script(r.bytes(MAX_SCRIPT)?.to_vec()),
            27 => Self::Chat(r.string(CHAT_CHARACTERS)?),
            28 => Self::ChallengeOption { option: r.u8()?, value: r.u8()? },
            29 => Self::EndChallenge,
            30 => Self::ListLobbies,
            31 => Self::JoinLobby { game: r.u32()? },
            _ => return Err(DecodeError("unknown client message")),
        };
        r.finish()?;
        Ok(message)
    }
}

impl ServerMessage {
    #[must_use]
    pub fn encode(&self) -> Vec<u8> {
        let mut w = Writer::new();
        match self {
            Self::Welcome { user_id, time } => {
                w.u8(0);
                w.u64(*user_id);
                w.u64(*time);
            }
            Self::Refused { reason } => {
                w.u8(1);
                w.u8(*reason);
            }
            Self::PlayNowResult { result, game } => {
                w.u8(2);
                w.u8(*result);
                w.u32(*game);
            }
            Self::RecipeStored { blob } => {
                w.u8(3);
                w.u64(*blob);
            }
            Self::GameJoined { game, attributes, players } => {
                w.u8(4);
                w.u32(*game);
                write_attributes(&mut w, attributes);
                w.varint(count(players.len()));
                for player in players {
                    player.write(&mut w);
                }
            }
            Self::GameJoinFailed { reason } => {
                w.u8(5);
                w.u8(*reason);
            }
            Self::PlayerJoin(player) => {
                w.u8(6);
                player.write(&mut w);
            }
            Self::PlayerLeave { user_id, reason } => {
                w.u8(7);
                w.u64(*user_id);
                w.u8(*reason);
            }
            Self::GameLeft { reason } => {
                w.u8(8);
                w.u8(*reason);
            }
            Self::Games(games) => {
                w.u8(9);
                w.varint(count(games.len()));
                for game in games {
                    w.u32(game.game);
                    write_attributes(&mut w, &game.attributes);
                    w.u8(game.participants);
                    w.u8(game.observers);
                    w.u8(game.max_participants);
                }
            }
            Self::Pong { time, server_time } => {
                w.u8(10);
                w.u64(*time);
                w.u64(*server_time);
            }
            Self::RemoteFrames { slot, run } => {
                w.u8(11);
                w.u8(*slot);
                write_run(&mut w, run);
            }
            Self::FrameAck { latest, mask } => {
                w.u8(12);
                w.u32(*latest);
                w.u32(*mask);
            }
            Self::Timers { open, lock, max_game, hurry, results_display } => {
                w.u8(16);
                for value in [open, lock, max_game, hurry, results_display] {
                    w.u32(*value);
                }
            }
            Self::Attributes { attributes, lock_time } => {
                w.u8(17);
                write_attributes(&mut w, attributes);
                w.u64(*lock_time);
            }
            Self::LoadRequest { number } => {
                w.u8(18);
                w.u32(*number);
            }
            Self::RecipeHead { user_id, size } => {
                w.u8(19);
                w.u64(*user_id);
                w.u32(*size);
            }
            Self::RecipeData { user_id, chunk, data } => {
                w.u8(20);
                w.u64(*user_id);
                w.u32(*chunk);
                w.bytes(data);
            }
            Self::Reset { players, kind } => {
                w.u8(21);
                for player in players {
                    w.u64(*player);
                }
                w.u8(*kind);
            }
            Self::Change { challenge_type, challenge_key, time, commit } => {
                w.u8(22);
                w.u32(*challenge_type);
                w.u64(*challenge_key);
                w.u64(*time);
                w.bool(*commit);
            }
            Self::AllPlayersComplete => w.u8(23),
            Self::FinalResults(rows) => {
                w.u8(24);
                w.varint(count(rows.len()));
                for row in rows {
                    w.u64(row.user_id);
                    w.signed(i64::from(row.ranking));
                    w.f32(row.time);
                    w.u32(row.score);
                    w.u32(row.finish_reason);
                    w.u32(row.progression_points);
                }
            }
            Self::ExitPostChallenge => w.u8(25),
            Self::GameRequest { request, value } => {
                w.u8(26);
                w.u8(*request);
                w.u8(*value);
            }
            Self::Broadcasted { from, data } => {
                w.u8(27);
                w.u64(*from);
                w.bytes(data);
            }
            Self::Renamed { nickname, accepted } => {
                w.u8(28);
                w.string(nickname);
                w.u8(u8::from(*accepted));
            }
            Self::Scripted { from, data } => {
                w.u8(29);
                w.u64(*from);
                w.bytes(data);
            }
            Self::ChatEnabled => w.u8(30),
            Self::Chat { user_id, text } => {
                w.u8(31);
                w.u64(*user_id);
                w.string(text);
            }
            Self::ChallengeOption { option, value, announce } => {
                w.u8(32);
                w.u8(*option);
                w.u8(*value);
                w.bool(*announce);
            }
            Self::ChallengeEnded => w.u8(33),
            Self::Lobbies(lobbies) => {
                w.u8(34);
                w.varint(count(lobbies.len()));
                for lobby in lobbies {
                    lobby.write(&mut w);
                }
            }
            Self::LobbyJoin { game, result } => {
                w.u8(35);
                w.u32(*game);
                w.u8(*result);
            }
        }
        w.into_vec()
    }

    /// # Errors
    /// A message the server does not send.
    pub fn decode(bytes: &[u8]) -> DecodeResult<Self> {
        let mut r = Reader::new(bytes);
        let message = match r.u8()? {
            0 => Self::Welcome { user_id: r.u64()?, time: r.u64()? },
            1 => Self::Refused { reason: r.u8()? },
            2 => Self::PlayNowResult { result: r.u8()?, game: r.u32()? },
            3 => Self::RecipeStored { blob: r.u64()? },
            4 => {
                let game = r.u32()?;
                let attributes = read_attributes(&mut r)?;
                let players = (0..bounded(r.varint()?, MAX_PLAYERS)?).map(|_| PlayerInfo::read(&mut r)).collect::<DecodeResult<_>>()?;
                Self::GameJoined { game, attributes, players }
            }
            5 => Self::GameJoinFailed { reason: r.u8()? },
            6 => Self::PlayerJoin(PlayerInfo::read(&mut r)?),
            7 => Self::PlayerLeave { user_id: r.u64()?, reason: r.u8()? },
            8 => Self::GameLeft { reason: r.u8()? },
            9 => {
                let games = (0..bounded(r.varint()?, MAX_GAMES)?)
                    .map(|_| Ok(GameInfo { game: r.u32()?, attributes: read_attributes(&mut r)?, participants: r.u8()?, observers: r.u8()?, max_participants: r.u8()? }))
                    .collect::<DecodeResult<_>>()?;
                Self::Games(games)
            }
            10 => Self::Pong { time: r.u64()?, server_time: r.u64()? },
            11 => Self::RemoteFrames { slot: read_slot(&mut r)?, run: read_run(&mut r)? },
            12 => Self::FrameAck { latest: r.u32()?, mask: r.u32()? },
            16 => Self::Timers { open: r.u32()?, lock: r.u32()?, max_game: r.u32()?, hurry: r.u32()?, results_display: r.u32()? },
            17 => Self::Attributes { attributes: read_attributes(&mut r)?, lock_time: r.u64()? },
            18 => Self::LoadRequest { number: r.u32()? },
            19 => Self::RecipeHead { user_id: r.u64()?, size: r.u32()? },
            20 => Self::RecipeData { user_id: r.u64()?, chunk: r.u32()?, data: r.bytes(RECIPE_CHUNK)?.to_vec() },
            21 => {
                let mut players = [0; MAX_PLAYERS];
                for player in &mut players {
                    *player = r.u64()?;
                }
                Self::Reset { players, kind: r.u8()? }
            }
            22 => Self::Change { challenge_type: r.u32()?, challenge_key: r.u64()?, time: r.u64()?, commit: r.bool()? },
            23 => Self::AllPlayersComplete,
            24 => {
                let rows = (0..bounded(r.varint()?, MAX_PLAYERS)?)
                    .map(|_| {
                        Ok(PlayerStats {
                            user_id: r.u64()?,
                            ranking: i16::try_from(r.signed()?).map_err(|_| DecodeError("ranking"))?,
                            time: r.f32()?,
                            score: r.u32()?,
                            finish_reason: r.u32()?,
                            progression_points: r.u32()?,
                        })
                    })
                    .collect::<DecodeResult<_>>()?;
                Self::FinalResults(rows)
            }
            25 => Self::ExitPostChallenge,
            26 => Self::GameRequest { request: r.u8()?, value: r.u8()? },
            27 => Self::Broadcasted { from: r.u64()?, data: r.bytes(MAX_BROADCAST)?.to_vec() },
            28 => Self::Renamed { nickname: r.string(MAX_NAME)?, accepted: r.u8()? != 0 },
            29 => Self::Scripted { from: r.u64()?, data: r.bytes(MAX_SCRIPT)?.to_vec() },
            30 => Self::ChatEnabled,
            31 => Self::Chat { user_id: r.u64()?, text: r.string(CHAT_CHARACTERS)? },
            32 => Self::ChallengeOption { option: r.u8()?, value: r.u8()?, announce: r.bool()? },
            33 => Self::ChallengeEnded,
            34 => Self::Lobbies((0..bounded(r.varint()?, MAX_GAMES)?).map(|_| LobbyInfo::read(&mut r)).collect::<DecodeResult<_>>()?),
            35 => Self::LobbyJoin { game: r.u32()?, result: r.u8()? },
            _ => return Err(DecodeError("unknown server message")),
        };
        r.finish()?;
        Ok(message)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn attributes() -> Attributes {
        std::array::from_fn(|index| format!("value {index}"))
    }

    #[test]
    fn client_messages_read_back() {
        let messages = vec![
            ClientMessage::Hello { nickname: "Skater One".into(), game_version: "1.0#BAM".into(), hardware: Vec::new() },
            ClientMessage::Hello {
                nickname: "Skater One".into(),
                game_version: "1.0#BAM".into(),
                hardware: vec![HardwareId::of(hardware::kind::MACHINE_ID, "3f2a9c0e7b2d4a6f8e1d5c3b2a190807"), HardwareId::of(hardware::kind::BOARD_SERIAL, "MBX-1H5T9")],
            },
            ClientMessage::PlayNow(PlayNow {
                kind: search::FIND_EXISTING_GAME,
                filters: vec![(0, "v#BAM".into()), (2, "SKATE".into())],
                preferences: vec![Preference { attribute: 3, value: "123".into(), weight: 100, fits: vec![("123".into(), 1.0), ("456".into(), -1.0)] }],
                numbers: vec![(5, 7)],
                max_players: 4,
            }),
            ClientMessage::JoinGame { game: 9, participant: true },
            ClientMessage::StoreRecipe(vec![1, 2, 3]),
            ClientMessage::ListGames { filter: Some((9, "true".into())), allow_full: false },
            ClientMessage::LoadRequest { number: 4 },
            ClientMessage::GameRequest { request: request::START_GAME, value: 1 },
            ClientMessage::RequestChange { challenge_type: 2, challenge_key: u64::MAX },
            ClientMessage::ResetAttributes(attributes()),
            ClientMessage::Results(GameResult { event_time: 1.5, score: -3, finish_reason: 1, ranking: 2 }),
            ClientMessage::Broadcast(vec![7; 100]),
            ClientMessage::Rename { nickname: "New Name".into() },
            ClientMessage::Script(vec![9; 300]),
            ClientMessage::FrameAcks(vec![(1, 2, 3)]),
            ClientMessage::Chat("gg, one more?".into()),
            ClientMessage::ChallengeOption { option: challenge_option::INFINITE_ROUNDS, value: 1 },
            ClientMessage::EndChallenge,
            ClientMessage::ListLobbies,
            ClientMessage::JoinLobby { game: 12 },
        ];
        for message in messages {
            assert_eq!(ClientMessage::decode(&message.encode()), Ok(message));
        }
    }

    #[test]
    fn server_messages_read_back() {
        let player = PlayerInfo { user_id: 77, name: "Skater".into(), participant: true, slot: 2 };
        let messages = vec![
            ServerMessage::Welcome { user_id: 5, time: 1_800_000_000 },
            ServerMessage::GameJoined { game: 3, attributes: attributes(), players: vec![player.clone()] },
            ServerMessage::PlayerJoin(player),
            ServerMessage::Timers { open: 1, lock: 2, max_game: 3, hurry: 4, results_display: 5 },
            ServerMessage::Attributes { attributes: attributes(), lock_time: 99 },
            ServerMessage::RecipeData { user_id: 5, chunk: 2, data: vec![9; RECIPE_CHUNK] },
            ServerMessage::Reset { players: [1, 2, 0, 0, 0, 0], kind: reset::CHALLENGE },
            ServerMessage::Change { challenge_type: 7, challenge_key: 8, time: 9, commit: true },
            ServerMessage::FinalResults(vec![PlayerStats { user_id: 1, ranking: -1, time: 2.0, score: 3, finish_reason: 4, progression_points: 5 }]),
            ServerMessage::Broadcasted { from: 4, data: vec![1, 2] },
            ServerMessage::Renamed { nickname: "New Name".into(), accepted: true },
            ServerMessage::Renamed { nickname: "Old".into(), accepted: false },
            ServerMessage::Scripted { from: 5, data: vec![3, 4, 5] },
            ServerMessage::ChatEnabled,
            ServerMessage::Chat { user_id: 3, text: "nice line".into() },
            ServerMessage::ChallengeOption { option: challenge_option::INFINITE_ROUNDS, value: 1, announce: true },
            ServerMessage::ChallengeOption { option: challenge_option::INFINITE_ROUNDS, value: 0, announce: false },
            ServerMessage::ChallengeEnded,
            ServerMessage::Lobbies(vec![
                LobbyInfo {
                    game: 4,
                    challenge_type: "SKATE".into(),
                    challenge_key: "-12345".into(),
                    max_players: 4,
                    phase: lobby_phase::IN_GAME,
                    players: vec!["Skater".into(), "O'Neil_the-2nd".into()],
                },
                LobbyInfo { game: 5, challenge_type: "OnlineFreeSkate".into(), challenge_key: "9".into(), max_players: 6, phase: lobby_phase::NONE, players: vec!["B".into()] },
            ]),
            ServerMessage::LobbyJoin { game: 4, result: lobby_join::PLAYING },
        ];
        for message in messages {
            assert_eq!(ServerMessage::decode(&message.encode()), Ok(message));
        }
    }

    #[test]
    fn a_sign_in_carries_at_most_sixteen_hardware_ids_whole() {
        let hello = |count: usize| ClientMessage::Hello {
            nickname: "Rob".into(),
            game_version: "v1".into(),
            hardware: (0..count).map(|index| HardwareId::of(hardware::kind::DISK, &format!("ata-Disk_{index:08}"))).collect(),
        };
        assert!(ClientMessage::decode(&hello(hardware::MAX_IDS).encode()).is_ok());
        assert!(ClientMessage::decode(&hello(hardware::MAX_IDS + 1).encode()).is_err(), "more IDs than a game sends");
        let whole = hello(1).encode();
        assert!(ClientMessage::decode(&whole[..whole.len() - 1]).is_err(), "a digest cut short");
        let mut longer = whole;
        longer.push(0);
        assert!(ClientMessage::decode(&longer).is_err(), "bytes past the last ID");
    }

    #[test]
    fn nicknames_are_what_the_prompt_makes() {
        let longest = "y".repeat(NICKNAME_CHARACTERS);
        for name in ["Skater 1", "a", "O'Neil", "some-one_2", "sixteen chars xx", longest.as_str()] {
            assert!(valid_nickname(name), "{name:?}");
        }
        let too_long = "y".repeat(NICKNAME_CHARACTERS + 1);
        for name in ["", " ", "   ", " lead", "trail ", "-_'", "tab\there", "a.b", "caf\u{e9}", too_long.as_str()] {
            assert!(!valid_nickname(name), "{name:?}");
        }
    }

    #[test]
    fn chat_lines_are_what_the_prompt_makes() {
        assert!(valid_chat("hi"));
        assert!(valid_chat(&"x".repeat(CHAT_CHARACTERS)));
        assert!(!valid_chat(&"x".repeat(CHAT_CHARACTERS + 1)));
        assert!(!valid_chat(""));
        assert!(!valid_chat(" hi"));
        assert!(!valid_chat("hi\nthere"));
        assert!(!valid_chat("caf\u{e9}"));
        assert!(ClientMessage::decode(&ClientMessage::Chat("x".repeat(CHAT_CHARACTERS + 1)).encode()).is_err());
    }
}
