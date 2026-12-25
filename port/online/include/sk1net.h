/* sk1net.h - the C interface of the online client (port/online/rust/sk1net-ffi).
 *
 * sk1net_connect starts a connection on a thread of its own and returns its handle; every other call takes that
 * handle. Messages are queued at once and sent by the connection's thread. Events come out one at a time from
 * sk1net_poll: what an event points at (strings, arrays, data) stays valid until the next sk1net_poll on that handle.
 * All calls are made from one thread.
 */
#ifndef SK1NET_H
#define SK1NET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Sk1NetClient Sk1NetClient;

enum
{
    SK1NET_ATTRIBUTES = 12,     /* Sk8::Net::Attribute_Count */
    SK1NET_MAX_PLAYERS = 6,     /* Sk8::Net::MAX_GAME_PLAYERS */
    SK1NET_HEADER_WORDS = 48,   /* SkaterPresentation::Data, as words */
    SK1NET_BONE_LANES = 12,     /* one pose bone: scale, rotation, translation */
    SK1NET_MAX_FRAME_WORDS = 64 /* a frame's game words (Sk1NetFrame::facts) at most: more are not sent */
};

/* Sk1NetEvent::kind */
enum
{
    SK1NET_EVENT_NONE = 0,
    SK1NET_EVENT_SIGNED_IN = 1,             /* user_id; value64[0] = server time (s since 1970) */
    SK1NET_EVENT_CLOCK = 2,                 /* value64[0] = server time; value32[0] = round trip (ms) */
    SK1NET_EVENT_DISCONNECTED = 3,          /* value32[0] = SK1NET_DISCONNECT_*, value32[1] = reason; attributes[0] = text */
    SK1NET_EVENT_PLAY_NOW_RESULT = 4,       /* value32[0] = result (Sk8::Net::PlayNowResult), value32[1] = game */
    SK1NET_EVENT_RECIPE_STORED = 5,         /* value64[0] = blob */
    SK1NET_EVENT_GAME_JOINED = 6,           /* value32[0] = game; attributes; players */
    SK1NET_EVENT_GAME_JOIN_FAILED = 7,      /* value32[0] = reason */
    SK1NET_EVENT_PLAYER_JOIN = 8,           /* players[0] */
    SK1NET_EVENT_PLAYER_LEAVE = 9,          /* user_id; value32[0] = reason */
    SK1NET_EVENT_GAME_LEFT = 10,            /* value32[0] = reason (0: the player's own leave) */
    SK1NET_EVENT_GAMES = 11,                /* games */
    SK1NET_EVENT_TIMERS = 12,               /* value32[0..4] = open, lock, max game, hurry, results display (s) */
    SK1NET_EVENT_ATTRIBUTES = 13,           /* attributes; value64[0] = lock time */
    SK1NET_EVENT_LOAD_REQUEST = 14,         /* value32[0] = load sequence */
    SK1NET_EVENT_RECIPE_HEAD = 15,          /* user_id; value32[0] = size */
    SK1NET_EVENT_RECIPE_DATA = 16,          /* user_id; value32[0] = chunk; data */
    SK1NET_EVENT_RESET = 17,                /* reset_players; value32[0] = reset type */
    SK1NET_EVENT_CHANGE = 18,               /* value32[0] = challenge type, value32[1] = commit; value64 = key, time */
    SK1NET_EVENT_ALL_PLAYERS_COMPLETE = 19,
    SK1NET_EVENT_FINAL_RESULTS = 20,        /* stats */
    SK1NET_EVENT_EXIT_POST_CHALLENGE = 21,
    SK1NET_EVENT_GAME_REQUEST = 22,         /* value32[0] = request, value32[1] = value */
    SK1NET_EVENT_BROADCASTED = 23,          /* user_id = sender; data = the packed native message */
    SK1NET_EVENT_RENAMED = 25,              /* value32[0] = accepted; attributes[0] = the name now in effect */
    SK1NET_EVENT_SCRIPTED = 26,             /* user_id = sender; data = a piece of its challenge script stream */
    SK1NET_EVENT_CHAT_ENABLED = 27,         /* the player's skater is in the game's world: its chat lines go out */
    SK1NET_EVENT_CHAT = 28,                 /* user_id = sender (this player too); attributes[0] = the line */
    SK1NET_EVENT_CHALLENGE_OPTION = 29,     /* value32[0] = SK1NET_OPTION_*, value32[1] = its value, value32[2] = the host has
                                               just changed it (else the room's value as a player joins, or an answer) */
    SK1NET_EVENT_CHALLENGE_ENDED = 30,      /* the host ended the Spot Battle in play */
    SK1NET_EVENT_LOBBIES = 31,              /* lobbies: the lobby browser's list, in the order it is shown */
    SK1NET_EVENT_LOBBY_JOIN = 32            /* value32[0] = game, value32[1] = SK1NET_LOBBY_* */
};

/* SK1NET_EVENT_GAME_JOIN_FAILED's reason */
enum
{
    SK1NET_JOIN_NO_GAME = 1,
    SK1NET_JOIN_FULL = 2,
    SK1NET_JOIN_PRIVATE = 3,
    SK1NET_JOIN_PLAYING = 4                 /* its challenge is played: it takes players again once it is over */
};

/* What a listed game is at (Sk1NetLobby::phase), and the answers to sk1net_join_lobby */
enum
{
    SK1NET_PHASE_NONE = 0,                  /* a free skate */
    SK1NET_PHASE_PRE_GAME = 1,              /* lobby skate before the challenge */
    SK1NET_PHASE_IN_GAME = 2,
    SK1NET_LOBBY_READY = 0,                 /* the game takes the player now: sk1net_join_game */
    SK1NET_LOBBY_FULL = 1,
    SK1NET_LOBBY_GONE = 2,
    SK1NET_LOBBY_PLAYING = 3                /* the game takes the player once its challenge is over */
};

/* The host's Challenge Options (sk1net_challenge_option, SK1NET_EVENT_CHALLENGE_OPTION) */
enum
{
    SK1NET_OPTION_INFINITE_ROUNDS = 1       /* a Spot Battle without a last round: 1 on, 0 off */
};

/* SK1NET_EVENT_DISCONNECTED's value32[0] */
enum
{
    SK1NET_DISCONNECT_UNREACHABLE = 1,
    SK1NET_DISCONNECT_REFUSED = 2,
    SK1NET_DISCONNECT_CLOSED = 3,
    SK1NET_DISCONNECT_TIMED_OUT = 4,
    SK1NET_DISCONNECT_NETWORK = 5
};

/* SK1NET_DISCONNECT_REFUSED's reason: the server is of another protocol, full, or of another version or build */
enum
{
    SK1NET_REFUSED_PROTOCOL = 1,
    SK1NET_REFUSED_FULL = 2,
    SK1NET_REFUSED_BUILD = 4
};

/* sk1net_play_now's kind */
enum
{
    SK1NET_SEARCH_CREATE_GAME = 0,
    SK1NET_SEARCH_FIND_EXISTING_GAME = 1,
    SK1NET_SEARCH_FIND_SERVER = 2,
    /* SK1NET_EVENT_PLAY_NOW_RESULT's results */
    SK1NET_PLAY_NOW_SUCCESS = 0,
    SK1NET_PLAY_NOW_NO_MATCH = 1,
    SK1NET_PLAY_NOW_NO_SERVER = 2,
    SK1NET_PLAY_NOW_CANCELED = 3
};

/* sk1net_submit_frame's flags */
enum
{
    SK1NET_FRAME_PLAYING = 1,       /* the local skater plays a challenge round: runs of 2 ticks, else 3 */
    SK1NET_FRAME_WATCHED = 2        /* the other players watch it: every tick of its runs carries the pose */
};

typedef struct Sk1NetPlayer
{
    uint64_t user_id;
    const char *name;
    uint32_t participant;
    uint32_t slot;
} Sk1NetPlayer;

typedef struct Sk1NetStats
{
    uint64_t user_id;
    int32_t ranking;
    float time;
    uint32_t score;
    uint32_t finish_reason;
    uint32_t progression_points;
} Sk1NetStats;

typedef struct Sk1NetGame
{
    uint32_t game;
    const char *attributes[SK1NET_ATTRIBUTES];
    uint32_t participants;
    uint32_t observers;
    uint32_t max_participants;
} Sk1NetGame;

/* A game of the lobby browser's list: its challenge as the game's attributes hold it, its players in slot order. */
typedef struct Sk1NetLobby
{
    uint32_t game;
    const char *challenge_type;
    const char *challenge_key;
    uint32_t max_players;
    uint32_t phase;             /* SK1NET_PHASE_* */
    const char *names[SK1NET_MAX_PLAYERS];
    uint32_t player_count;
} Sk1NetLobby;

/* One tick of the local skater: its SkaterPresentation::Data as words, its whole pose (pose_bones bones of
 * SK1NET_BONE_LANES floats: scale, rotation, translation) and its audio record (AudioPresentation::SkaterData as floats,
 * which go out with the pose samples, and words, which go out every tick). */
typedef struct Sk1NetFrame
{
    uint32_t header[SK1NET_HEADER_WORDS];
    const float *pose;
    uint32_t pose_bones;
    const float *audio_floats;
    uint32_t audio_float_count;
    const uint32_t *audio_words;
    uint32_t audio_word_count;
    const uint32_t *facts;      /* the game's words, every tick: the player's challenge state (game/facts.cpp), its trick
                                   HUD and visual director records (game/watching.cpp) */
    uint32_t fact_count;
    const float *camera;        /* the game camera: position, rotation quaternion (x, y, z, w), vertical field of view */
    uint32_t camera_count;      /* 8, else no camera */
} Sk1NetFrame;

/* One tick of a remote skater as the playout shows it: the header (its root blended; words 0 to 31 not sent), the
 * pose blended between the samples around the moment shown, whether a teleport lies between the moment shown last
 * and this one, and the moment. */
typedef struct Sk1NetShown
{
    uint32_t header[SK1NET_HEADER_WORDS];
    const float *pose;
    uint32_t pose_bones;
    uint32_t teleported;
    double moment;              /* the moment shown, in the sender's ticks */
    const float *audio_floats;  /* the audio record of the frame the moment falls in */
    uint32_t audio_float_count;
    const uint32_t *audio_words;
    uint32_t audio_word_count;
    const uint32_t *facts;      /* the game's words of the frame the moment falls in */
    uint32_t fact_count;
    uint32_t repeated;          /* the moment falls in the tick shown before: its one-off events were heard */
    float camera[8];            /* the player's game camera at the moment (as Sk1NetFrame's), when has_camera */
    uint32_t has_camera;
} Sk1NetShown;

typedef struct Sk1NetEvent
{
    uint32_t kind;
    uint64_t user_id;
    uint64_t value64[2];
    uint32_t value32[6];
    const char *attributes[SK1NET_ATTRIBUTES];
    const uint8_t *data;
    uint32_t data_size;
    const Sk1NetPlayer *players;
    uint32_t player_count;
    uint64_t reset_players[SK1NET_MAX_PLAYERS];
    const Sk1NetStats *stats;
    uint32_t stat_count;
    const Sk1NetGame *games;
    uint32_t game_count;
    const Sk1NetLobby *lobbies;
    uint32_t lobby_count;
} Sk1NetEvent;

typedef struct Sk1NetFilter
{
    uint32_t attribute;
    const char *value;
} Sk1NetFilter;

typedef struct Sk1NetPreference
{
    uint32_t attribute;
    const char *value;
    uint32_t weight;
    const char *const *labels;
    const float *fits;
    uint32_t label_count;
} Sk1NetPreference;

typedef struct Sk1NetNumber
{
    uint32_t attribute;
    int32_t value;
} Sk1NetNumber;

/* The 32-bit game's layout, as sk1net-ffi/src/lib.rs checks it on its side. */
#if defined(__cplusplus) && UINTPTR_MAX == 0xffffffffu
static_assert(sizeof(Sk1NetPlayer) == 24 && sizeof(Sk1NetStats) == 32, "sk1net's players and stats");
static_assert(sizeof(Sk1NetShown) == 280 && offsetof(Sk1NetShown, moment) == 208 && offsetof(Sk1NetShown, has_camera) == 276, "sk1net's shown frame");
static_assert(sizeof(Sk1NetEvent) == 192 && offsetof(Sk1NetEvent, user_id) == 8 && offsetof(Sk1NetEvent, reset_players) == 120, "sk1net's event");
#endif

Sk1NetClient *sk1net_connect(const char *server, const char *nickname, const char *version);
void sk1net_destroy(Sk1NetClient *client);
int sk1net_poll(Sk1NetClient *client, Sk1NetEvent *event);
void sk1net_build_id(char *buffer, uint32_t size);
/* The version the game and the server have to share (port/online/server-version.txt). */
const char *sk1net_version(void);
uint32_t sk1net_header_words(void);
void sk1net_set_loading(Sk1NetClient *client, int loading);

void sk1net_play_now(Sk1NetClient *client, uint32_t kind, const Sk1NetFilter *filters, uint32_t filter_count,
                     const Sk1NetPreference *preferences, uint32_t preference_count, const Sk1NetNumber *numbers,
                     uint32_t number_count, uint32_t max_players);
void sk1net_cancel_play_now(Sk1NetClient *client);
void sk1net_join_game(Sk1NetClient *client, uint32_t game, int participant);
void sk1net_leave_game(Sk1NetClient *client);
void sk1net_store_recipe(Sk1NetClient *client, const void *data, uint32_t size);
void sk1net_list_games(Sk1NetClient *client, int has_filter, uint32_t attribute, const char *value, int allow_full);
/* The lobby browser: the public games (SK1NET_EVENT_LOBBIES; asked for more than once a second it goes unanswered), and
 * whether one of them takes the player now (SK1NET_EVENT_LOBBY_JOIN). */
void sk1net_list_lobbies(Sk1NetClient *client);
void sk1net_join_lobby(Sk1NetClient *client, uint32_t game);
void sk1net_busy(Sk1NetClient *client);

void sk1net_load_done(Sk1NetClient *client);
void sk1net_load_request(Sk1NetClient *client, uint32_t number);
void sk1net_recipe_request(Sk1NetClient *client, uint64_t user_id);
void sk1net_game_request(Sk1NetClient *client, uint32_t request, uint32_t value);
void sk1net_request_change(Sk1NetClient *client, uint32_t challenge_type, uint64_t challenge_key);
void sk1net_reset_attributes(Sk1NetClient *client, const char *const *attributes);
void sk1net_complete(Sk1NetClient *client);
void sk1net_results(Sk1NetClient *client, float event_time, int32_t score, int32_t finish_reason, int32_t ranking);
void sk1net_broadcast(Sk1NetClient *client, const void *data, uint32_t size);
/* The player's new name (1 to 16 letters, digits, spaces, -, _ and '), outside a game: SK1NET_EVENT_RENAMED answers. */
void sk1net_rename(Sk1NetClient *client, const char *nickname);
/* A piece of the running turn-based challenge's script stream (game/turns.cpp), for the challenge's other players:
 * SK1NET_EVENT_SCRIPTED there. At most 4096 bytes; a longer one is not sent. */
void sk1net_script(Sk1NetClient *client, const void *data, uint32_t size);
/* A chat line for the game's members (SK1NET_EVENT_CHAT there, here too): 1 to 200 printable ASCII characters or
 * spaces, none at either end; another is not sent. The server relays it after SK1NET_EVENT_CHAT_ENABLED. */
void sk1net_chat(Sk1NetClient *client, const char *line);
/* The host's Challenge Options: an option's new value, in lobby skate (SK1NET_EVENT_CHALLENGE_OPTION to every member
 * when it changed it, else to this player with the value in effect). */
void sk1net_challenge_option(Sk1NetClient *client, uint32_t option, uint32_t value);
/* The host ends the Spot Battle in play (SK1NET_EVENT_CHALLENGE_ENDED to every member). */
void sk1net_end_challenge(Sk1NetClient *client);
/* Replay frames. Every call on the thread that polls. sk1net_tick once a simulation tick, before that tick's frames;
 * sk1net_submit_frame the local skater's frame with its SK1NET_FRAME_ flags (a run ends on every 2nd tick while it
 * plays a challenge round, else every 3rd, and at a teleport and the tick after; a run's last tick carries the pose,
 * and every tick while it is watched); sk1net_remote_frame a remote player's skater at this tick (1), or 0 while it does
 * not show; its pose stays valid until the next call. The other players' frames reach their skaters through
 * sk1net_poll, and leave with them. */
void sk1net_tick(Sk1NetClient *client);
uint32_t sk1net_local_tick(Sk1NetClient *client);
void sk1net_submit_frame(Sk1NetClient *client, const Sk1NetFrame *frame, int flags);
int sk1net_remote_frame(Sk1NetClient *client, uint64_t user_id, Sk1NetShown *out);
void sk1net_remote_held(Sk1NetClient *client, uint64_t user_id, uint32_t *held, uint32_t *counted);
/* For the log: the runs and the samples of a remote player's skater received since the last call. */
void sk1net_remote_received(Sk1NetClient *client, uint64_t user_id, uint32_t *runs, uint32_t *samples);
/* For the log: 1 and the remote skater's frame count, newest tick, last arrival's local tick and this console's tick;
 * 0 before its first frame. */
int sk1net_remote_status(Sk1NetClient *client, uint64_t user_id, uint32_t *values);

#ifdef __cplusplus
}
#endif

#endif /* SK1NET_H */
