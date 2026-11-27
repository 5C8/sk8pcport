// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice ini file readers (juice.ini, build label, change list) and the Juice protocol enums and structs.

#ifndef JUICE_INIREADER_H
#define JUICE_INIREADER_H

#if defined _MSC_VER
    #pragma once
#endif

// winnt.h (_RTL_CRITICAL_SECTION) only compiles after the base types xtl.h defines first.
#include <xtl.h>

#include "rw/core/stdc/string.h"

namespace Juice {

/// Juice protocol message ids: one block of 100 ids per subsystem (admin, monitoring, logging,
/// coverage, replay, RPC, online, error, ...), split into *_FROM_CLIENT and *_FROM_SERVER messages.
enum Command
{
    JUICE_ADMIN_FROM_CLIENT = 0,
    CONNECTION = 1,
    SYSTEM_INIT = 2,
    FRAME_UPDATE = 3,
    CONSOLE_DISCONNECT = 4,
    VERSION_INFO_PCCLIENT = 5,
    VERSION_INFO_CONSOLE = 6,
    VERSION_INFO_SERVER = 7,
    REDIRECT_CONNECTION = 8,
    JUICE_CONN_PAUSE = 9,
    SYSTEM_FATAL_SHUTOFF = 10,
    SYSTEM_CONSOLE_PAUSE_STATE = 11,
    SYSTEM_SET_LANGUAGE = 12,
    NO_MESSAGE = 13,
    ASSIGN_CONSOLE_SEAT = 14,
    ASSIGN_CONSOLE_SEAT_CALLBACK = 15,
    SYSTEM_PAUSED_BY_CONSOLE = 16,
    SYSTEM_RESUMED_BY_CONSOLE = 17,
    MSG_SYNC = 18,
    DESYNC_DISCONNECT = 19,
    GATEWAY_CONNECTION_INFO = 20,
    JUICE_ADMIN_FROM_SERVER = 50,
    SYSTEM_STATUS = 51,
    SYSTEM_PAUSE_GAME = 52,
    SYSTEM_FILTER_COMMANDS = 53,
    JUICE_DISABLE_SYSTEM = 54,
    SYSTEM_AUTOMATION_MODE = 55,
    SYSTEM_SCRIPTING_MODE = 56,
    SYSTEM_USER_MODE = 57,
    SYSTEM_AUTOMATION_CRASH_REBOOT = 58,
    SYSTEM_AUTOMATION_DISCONNECT_REBOOT = 59,
    SYSTEM_RESET = 60,
    SYSTEM_SHUTDOWN_CLIENT = 61,
    SYSTEM_ACTIVATE_CLIENT = 62,
    SYSTEM_MANAGER_INIT = 63,
    SYSTEM_CLIENT_ALERT = 64,
    SYSTEM_CONSOLE_CONNECTED_TIME = 65,
    SYSTEM_MGR_DISABLE = 99,
    JUICE_MONITOR_FROM_CLIENT = 100,
    MONITORING_INIT = 101,
    MONITORING_VARIABLE = 102,
    MONITORING_UPDATE = 103,
    JUICE_MONITOR_FROM_SERVER = 150,
    MONITORING_ENABLE = 151,
    MONITORING_DISABLE = 152,
    MONITORING_REFRESH = 153,
    MONITORING_MODIFY_VALUE = 154,
    MONITORING_MODIFY_FRAME = 155,
    MONITORING_MGR_DISABLE = 199,
    JUICE_LOG_FROM_CLIENT = 200,
    LOGGING_INIT = 201,
    LOGGING_DEBUG_OUTPUT = 202,
    JUICE_LOG_FROM_SERVER = 250,
    LOGGING_ENABLE = 251,
    LOGGING_DISABLE = 252,
    LOGGING_CLIENT_ENABLE = 253,
    LOGGING_CLIENT_DISABLE = 254,
    LOGGING_STATUS = 255,
    LOGGING_REQUEST_STATUS = 256,
    LOGGING_MGR_DISABLE = 299,
    JUICE_COVG_FROM_CLIENT = 300,
    COVERAGE_INIT = 301,
    COVERAGE_POINT = 302,
    COVERAGE_HIT = 303,
    COVERAGE_ASSET = 304,
    COVERAGE_PACKAGE = 305,
    COVERAGE_STAT = 306,
    COVERAGE_EVENT = 307,
    GAME_TRACKER = 308,
    COVERAGE_ADVANCE_CYCLE = 309,
    COVERAGE_ASSET_SET = 310,
    COVERAGE_VASSET_SET = 311,
    JUICE_COVG_FROM_SERVER = 350,
    COVERAGE_ENABLE = 351,
    COVERAGE_DISABLE = 352,
    COVERAGE_ENABLE_GAMEAREA = 353,
    COVERAGE_DISABLE_GAMEAREA = 354,
    COVERAGE_REQUEST_ALL = 355,
    COVERAGE_MGR_DISABLE = 399,
    JUICE_REPLAY_FROM_CLIENT = 400,
    REPLAY_REQUEST_INIT = 401,
    REPLAY_OUTGOING_DATA = 402,
    REPLAY_CREATE_FILE = 403,
    REPLAY_OPEN_FILE = 404,
    REPLAY_CLOSE_FILE = 405,
    REPLAY_GET_NEXT_DATA = 406,
    REPLAY_DESYNC = 407,
    REPLAY_VERIFY_RESULT = 408,
    REPLAY_FILE_HEADER_ERROR = 409,
    SEGMENT_INCOMING_DATA = 410,
    JUICE_REPLAY_FROM_SERVER = 450,
    REPLAY_INIT = 451,
    REPLAY_INCOMING_DATA = 452,
    REPLAY_END_OF_FILE = 453,
    REPLAY_SAVE_GAME = 454,
    CLIENT_PLABACK_REQUEST = 455,
    REPLAY_CANCEL_PLAYBACK_REQUEST = 456,
    REPLAY_AUTO_SAVE_TRIGGERED = 457,
    REPLAY_UPDATE_CLIENT = 458,
    REPLAY_SEGMENT_STATE_REQUEST = 459,
    REPLAY_DISABLE = 460,
    REPLAY_MGR_DISABLE = 499,
    JUICE_RPC_FROM_CLIENT = 500,
    RPC_INIT = 501,
    RPC_REGISTER = 502,
    RPC_RESULT = 503,
    JTL_ASYNC_EVENT = 504,
    JTL_REGISTER_ASYNC_EVENT = 505,
    JTL_UNREGISTER_ASYNC_EVENT = 506,
    JTL_FORWARD_INIT_SCRIPT = 507,
    RPC_INIT_COMPLETE = 508,
    RPC_FORWARD_TO_CLIENT_INIT = 509,
    RPC_FORWARD_TO_CLIENT = 510,
    RPC_FORWARD_TO_CLIENT_COMPLETE = 511,
    JUICE_RPC_FROM_SERVER = 550,
    RPC_EXECUTE = 551,
    RPC_MGR_DISABLE = 599,
    JUICE_ONLINE_MANAGMENT_FROM_CONSOLE = 600,
    BEGIN_ONLINE_SESSION = 601,
    END_ONLINE_SESSION = 602,
    BEGIN_ONLINE_GAME = 603,
    END_ONLINE_GAME = 604,
    SET_ONLINE_GAME_STATUS = 605,
    JUICE_ONLINE_MANAGMENT_FROM_SERVER = 650,
    ONLINE_MGR_DISABLE = 699,
    JUICE_ERROR_FROM_CLIENT = 700,
    ERROR_VERIFY_FUNCTION = 701,
    ERROR_PRE_CRASH = 702,
    ERROR_CRASH = 703,
    ERROR_POST_CRASH = 704,
    ERROR_ASSERT = 705,
    ERROR_JUICE_SYSTEM = 706,
    ERROR_REQUEST_INIT = 707,
    ERROR_THREAD_CALLSTACK_HEADER = 708,
    ERROR_THREAD_CALLSTACK = 709,
    ERROR_THREAD_HANG = 710,
    ERROR_THREAD_REVIVE = 711,
    JUICE_ERROR_FROM_SERVER = 750,
    ERROR_INIT = 751,
    ERROR_LOAD_FROM_DB = 752,
    ERROR_MGR_DISABLE = 799,
    JUICE_PAD_CONFIG_FROM_CLIENT = 800,
    PAD_FREQUENCY_VALUE_FROM_CLIENT = 801,
    PAD_MONKEY_STATE_FROM_CLIENT = 802,
    PAD_BUTTON_STATE_FROM_CLIENT = 803,
    PAD_FE_CAPTURE_EXT_AND_STATE = 804,
    PAD_FE_CAPTURE_KEY_AND_STATE = 805,
    PAD_FE_CAPTURE_STATE_END = 806,
    PAD_FE_CONTROL_EXT_AND_STATE = 807,
    PAD_FE_CONTROL_STATE = 808,
    PAD_FE_CONTROL_STATE_END = 809,
    JUICE_PAD_CONFIG_FROM_SERVER = 850,
    PAD_FREQUENCY_VALUE_FROM_SERVER = 851,
    PAD_MONKEY_STATE_FROM_SERVER = 852,
    PAD_BUTTON_STATE_FROM_SERVER = 853,
    PAD_SCRIPT_COMMAND = 854,
    PAD_AUTO_SCRIPT_INIT = 855,
    PAD_MONKEY_INIT = 856,
    PAD_MONKEY_ENABLE_DISABLE = 857,
    PAD_AUTO_SCRIPT_ENABLE_DISABLE = 858,
    PAD_FE_CAPTURE_START = 859,
    PAD_FE_CAPTURE_STOP = 860,
    PAD_FE_CONTROL_START = 861,
    PAD_FE_CONTROL_STOP = 862,
    PAD_FE_CONTROL_KEY = 863,
    PAD_FE_SCREEN_STATE = 864,
    PAD_FE_RECORD_ENABLE_DISABLE = 865,
    PAD_MGR_DISABLE = 899,
    JUICE_THREAD_FROM_CLIENT = 900,
    THREAD_CHECKPOINT = 901,
    THREAD_END = 902,
    THREAD_NAME = 903,
    THREAD_CPU = 904,
    THREAD_MANAGER_INIT = 905,
    THREAD_REGISTER = 906,
    THREAD_BUFFER_DUMP = 907,
    JUICE_THREAD_FROM_SERVER = 950,
    THREAD_CONSOLE_INIT = 951,
    THREAD_PAUSE = 952,
    THREAD_CONTINUE = 953,
    THREAD_REQUEST_ALL_CALLSTACKS = 954,
    THREAD_SET_UPDATE_INTERVAL = 955,
    THREAD_PAUSE_FOR_DURATION = 956,
    THREAD_SET_JUICE_CYCLE = 957,
    THREAD_DELAY = 958,
    THREAD_SET_TIMEOUT = 959,
    THREAD_MONKEY = 960,
    THREAD_MONKEY_TYPE = 961,
    THREAD_MGR_DISABLE = 999,
    JUICE_REMOTE_FILE_FROM_CLIENT = 1000,
    REMOTE_FILE_OPEN = 1001,
    REMOTE_FILE_CLOSE = 1002,
    REMOTE_FILE_WRITE = 1003,
    REMOTE_FILE_REQUEST_FOR_DATA = 1004,
    REMOTE_FILE_STATUS_REQUEST = 1005,
    REMOTE_FILE_FLUSH = 1006,
    JUICE_REMOTE_FILE_FROM_SERVER = 1050,
    REMOTE_FILE_INCOMING_DATA = 1051,
    REMOTE_FILE_STATUS = 1052,
    REMOTE_FILE_MGR_DISABLE = 1099,
    JUICE_SCREENSHOT_FROM_SERVER = 1100,
    JUICE_SCREENSHOT_ENABLE = 1101,
    JUICE_SCREENSHOT_DISABLE = 1102,
    JUICE_SCREENSHOT_INIT = 1103,
    JUICE_SCREENSHOT_DEBUGIP = 1104,
    JUICE_TAKE_SCREENSHOT_FROM_CONSOLE = 1105,
    JUICE_TAKE_SCREENSHOT = 1106,
    JUICE_SCREENSHOT = 1107,
    JUICE_SCREENSHOT_EVENT_INFO = 1108,
    JUICE_SCREENSHOT_GET_EVENT_INFO = 1109,
    JUICE_SCREENSHOT_ADD_EVENT_FROM_CLIENT = 1110,
    JUICE_SCREENSHOT_UNAVAILABLE = 1111,
    JUICE_SCREENSHOT_IMAGE_TYPE = 1112,
    SCREENSHOT_MGR_DISABLE = 1199,
    JUICE_FE_FROM_SERVER = 1200,
    FE_ENABLE = 1201,
    FE_DISABLE = 1202,
    FE_MANAGER_INIT = 1203,
    FE_ATTRIBUTE_VALUE = 1204,
    FE_SET_CONTEXT = 1205,
    FE_BUTTON_PRESS_FROM_CONSOLE = 1206,
    FE_BUTTON_PRESS_FROM_SERVER = 1207,
    FE_TRANSITION_DELIMITER_FROM_SERVER = 1208,
    FE_TRANSITION_DELIMITER_FROM_CONSOLE = 1209,
    FE_CONTEXT_REGISTRATION = 1210,
    FE_CONTEXT_CATEGORY_REGISTRATION = 1211,
    FE_INIT_COMPLETE = 1212,
    FE_RE_INITIALIZE_FROM_SERVER = 1213,
    FE_GOTO_RESULT = 1214,
    FE_SOAK_RESULT = 1215,
    FE_FROM_CLIENT = 1250,
    FE_GOTO = 1251,
    FE_SOAK = 1252,
    FE_MGR_DISABLE = 1299,
    JUICE_METRICS_FROM_SERVER = 1300,
    METRICS_ENABLE = 1301,
    METRICS_DISABLE = 1302,
    METRICS_INIT = 1303,
    METRICS_MEMORY = 1304,
    METRICS_MGR_DISABLE = 1399,
    JUICE_JOBMANAGER_FROM_CONSOLE = 1400,
    JOBMANAGER_INIT = 1401,
    JOBMANAGER_JOB_UPDATE = 1402,
    JOBMANAGER_JOB_NAME = 1403,
    JUICE_JOBMANAGER_FROM_SERVER = 1450,
    JOBMANAGER_CONSOLE_INIT = 1451,
    JOBMANAGER_SET_UPDATE_INTERVAL = 1452,
    JOBMANAGER_RESET = 1453,
    JOBMANAGER_DISABLE = 1499,
    CONSOLES_REQUEST_FROM_EXTERN = 1700,
    CONSOLES_LIST_RESPONCE = 1701,
    EXTERNAL_CLIENT_INIT_TO_SERVER = 1702,
    SERVER_INIT_TO_CLIENT = 1703,
    EXTERNAL_SUBSCRIPTION_LIST = 1704,
    SUBSCRIPTION_ACKNOWLEDGEMENT = 1705,
    EXTERNAL_UNSUBSCRIPTION_LIST = 1706,
    UNSUBSCRIPTION_ACKNOWLEDGEMENT = 1707,
    CONNECTING_CONSOLE_NAME = 1708,
    NOTIFY_EXTERN_OF_NEW_CONSOLE = 1709,
    EXTERNAL_TERMINATION_NOTICE = 1710,
    EXTERNAL_TERMINATION_ACK = 1711,
    NEW_CONSOLE_ADDED = 1712,
    EXISTING_CONSOLE_REMOVED = 1713,
    SCRIPT = 1716,
    SCRIPT_RESULT = 1717,
    REMOTE_TASK_DELIVERY = 1719,
    RPC = 1720,
    SEGMENT = 1721,
    REMOTE_RPC_CALL_RESULT = 1722,
    SEGMENT_RESULT = 1723,
    SCRIPT_LIST = 1724,
    RPC_LIST = 1725,
    SEGMENT_LIST = 1726,
    SCRIPT_LIST_REQUEST = 1727,
    RPC_LIST_REQUEST = 1728,
    SEGMENT_LIST_REQUEST = 1729,
    USING_JFL_MESSAGE = 1800,
    JUICE_SEGMENT_FROM_CLIENT = 1900,
    SEGMENT_STATE_REPLY = 1901,
    SEGMENT_OUTGOING_DATA = 1902,
    SEGMENT_CLOSE_FILE = 1903,
    SEGMENT_GET_NEXT_DATA = 1904,
    SEGMENT_UPDATE_FILE_POS = 1905,
    SEGMENT_DESYNC = 1906,
    JUICE_END_OF_GAME_FROM_CLIENT = 2000,
    GAME_EXPLORER_END_OF_GAME = 2001,
    GAME_EXPLORER_ADD_GAME = 2002,
    GAME_EXPLORER_SAVE_NOTES = 2003,
    JUICE_END_OF_GAME_FROM_SERVER = 2050,
    JUICE_DEBUG_FROM_CONSOLE = 2100,
    CONSOLE_DEBUG_LEVEL_1 = 2101,
    CONSOLE_DEBUG_LEVEL_2 = 2102,
    CONSOLE_DEBUG_LEVEL_3 = 2103,
    JUICE_DEBUG_FROM_SERVER = 2150,
    JUICE_SETTINGS_FROM_CLIENT = 2160,
    JUICE_SETTINGS_FROM_SERVER = 2250,
    SETTINGS_REPLAY_ENABLE = 2251,
    SETTINGS_REPLAY_AUTO = 2252,
    SETTINGS_ENABLE_CLIENT_JCS = 2253,
    JUICE_TOTAL_NUM_MESSAGES = 2254,
};

/// Why the Juice server rejected a console connection.
enum ConnectionRejection
{
    UNSPECIFED = 0,
    PROTOCOL_MISMATCH = 1,
    NOT_IN_DB = 2,
    UNREGISTERED_CONSOLE_NOT_ALLOWED = 3,
    FAILED_RECONNECT = 4,
};

/// How a console connects to the Juice server (first connect or a reconnect).
enum ConnectionType
{
    INTIAL_CONNECT = 0,
    ONLINE_RECONNECT = 1,
    RECONNECT = 2,
    NUM_OF_TYPES = 3,
};

/// Game cycle level a logged Juice statistic belongs to (JuiceDynamicLogGlobalStat).
enum GameLevel
{
    LEVEL1 = 1,
    LEVEL2 = 2,
    LEVEL3 = 3,
    LEVEL4 = 4,
    LEVEL5 = 5,
    LEVEL6 = 6,
    LEVEL7 = 7,
    LEVEL8 = 8,
    LEVEL9 = 9,
    GAME_CYCLE_NUM_CYCLES = 10,
};

/// Base ini reader: ReadFromIniFile loads a file through the derived reader (GetDataFromFile),
/// lets it parse the data (SetFromIniFile; ReadIniLine splits off one group/key/value line) and
/// frees it (DeleteData).
class IIniReader
{
public:
    // 0x82A95428
    IIniReader()
    {
    }

    // 0x82A95440
    virtual ~IIniReader()
    {
    }

    bool StringBeginsWith(const char *string1, const char *string2);

    virtual int ReadFromIniFile(const char *szFileName, const char *szKeyPrefix);

protected:
    virtual int ReadIniLine(const char *pFileData, int nFileBytes, int iOffset, char *szGroup, char *szKey, char *szValue);

    virtual void ToUpperCase(char *sz);

    virtual char *GetDataFromFile(const char *, int *) = 0;

    virtual void DeleteData(char *) = 0;

    virtual int IniStringCompare(const char *, const char *) = 0;

    virtual int SetFromIniFile(const char *, int, const char *) = 0;
};

/// Reads a build label file: its first line becomes SkateJuiceExtension's label build name.
class IniReaderBuildLabel : public IIniReader
{
public:
    IniReaderBuildLabel();

    virtual ~IniReaderBuildLabel();

private:
    virtual char *GetDataFromFile(const char *filename, int *size);

    // 0x82A96338
    virtual int IniStringCompare(const char *string1, const char *string2)
    {
        return rw::core::stdc::StringCompare(string1, string2);
    }

    virtual int SetFromIniFile(const char *pFileData, int nFileBytes, const char *szKeyPrefix);

    virtual void DeleteData(char *pntr);
};

/// Reads data\Changes.txt into SkateJuiceExtension's label build name (with the " Opt-Debug" suffix).
class IniReaderChanges : public IIniReader
{
public:
    IniReaderChanges();

    virtual ~IniReaderChanges();

private:
    virtual char *GetDataFromFile(const char *filename, int *size);

    // 0x82A96388
    virtual int IniStringCompare(const char *string1, const char *string2)
    {
        return rw::core::stdc::StringCompare(string1, string2);
    }

    virtual int SetFromIniFile(const char *pFileData, int nFileBytes, const char *szKeyPrefix);

    virtual void DeleteData(char *pntr);
};

/// Reads data\Juice.ini: Juice server IPs (QA, VMC, CATT, dev, override) and the console's own IP.
class IniReaderJuiceIni : public IIniReader
{
protected:
    static const int maxKeyLength = 256;
    static const int maxValueLength = 1024;
    static const int maxConfigLength = 128;
private:
    static const int IP_STRING = 16;
    char mServerIp_Qa[IP_STRING];
    char mServerIp_Vmc[IP_STRING];
    char mServerIp_Catt[IP_STRING];
    char mServerIp_Dev[IP_STRING];
    char mLocalIp[IP_STRING];
    bool mServerIpSet;
    bool mServerPortSet;

public:
    IniReaderJuiceIni();

    virtual ~IniReaderJuiceIni();

private:
    virtual char *GetDataFromFile(const char *filename, int *size);

    // 0x82A96268
    virtual int IniStringCompare(const char *string1, const char *string2)
    {
        return rw::core::stdc::StringCompare(string1, string2);
    }

    virtual int SetFromIniFile(const char *pFileData, int nFileBytes, const char *szKeyPrefix);

    virtual void DeleteData(char *pntr);

    void SetJuiceVars(const char *config, const char *value);

    bool SetLocalIp();

    bool SelectAndSetServerIp();
};

/// Type tag of a Juice value ('s' string, 'i' int, 'f' float).
enum JuiceDataType
{
    STRING = 115,
    INT = 105,
    FLOAT = 102,
};

/// Remote file flush scope: one file or all.
enum JuiceFileFlush
{
    SINGLE = 0,
    ALL = 1,
};

/// Open mode of a file on the Juice server.
enum JuiceFileMode
{
    READ = 0,
    WRITE = 1,
    OVERWRITE = 2,
    UNKNOWN_MODE = 3,
};

/// Status of a remote file on the Juice server (negative values are errors).
enum JuiceFileStatus
{
    UNKNOWN = -4,
    INVALID_ARG = -3,
    INVALID_FILE_HANDLE = -2,
    REMOTE_EOF = -1,
    OPENED = 0,
};

/// Content type of a remote file on the Juice server.
enum JuiceFileType
{
    DATA = 0,
    TEXT = 1,
    INVALID = 2,
};

/// Console language reported to the Juice server (SYSTEM_SET_LANGUAGE).
enum JuiceLanguage
{
    UNKNOWN_LANG = 0,
    ENGLISH = 1,
    BRAZ_PORTUGUESE = 2,
    CHINESE_SIMPLIFIED = 3,
    CHINESE_TRADITIONAL = 4,
    CZECH = 5,
    DANISH = 6,
    DUTCH = 7,
    FINNISH = 8,
    FRENCH = 9,
    GERMAN = 10,
    GREEK = 11,
    HEBREW = 12,
    HUNGARIAN = 13,
    ITALIAN = 14,
    JAPANESE = 15,
    KOREAN = 16,
    NORWEGIAN = 17,
    POLISH = 18,
    PORTUGUESE = 19,
    RUSSIAN = 20,
    SPANISH = 21,
    SWEDISH = 22,
    THAI = 23,
    MEXICAN_SPANISH = 24,
    NUM_LANGUAGES = 25,
};

/// Online game type reported to the Juice server (BEGIN_ONLINE_GAME).
enum JuiceOnlineGameType
{
    DEFAULT = 0,
    RANKED = 1,
    UNRANKED = 2,
    NUM_GAME_TYPES = 3,
};

/// Data channels of a Juice replay recording.
enum ReplayChannel
{
    REPLAY_CHANNEL_NONE = 0,
    REPLAY_CHANNEL_FILE_HEADER = 1,
    REPLAY_CHANNEL_CONFIG = 2,
    REPLAY_CHANNEL_JOYEVENTS = 3,
    REPLAY_CHANNEL_TIMESTEP = 4,
    REPLAY_CHANNEL_CHECKSUM = 5,
    REPLAY_CHANNEL_LOOP_COUNTER = 6,
    REPLAY_CHANNEL_QUEUEDFILE_STATUS = 7,
    REPLAY_CHANNEL_MOVIE_PLAYER_STATUS = 8,
    REPLAY_CHANNEL_MEMORY_CARD = 9,
    REPLAY_CHANNEL_TRACK_STREAMER = 10,
    REPLAY_CHANNEL_RANDOM = 11,
    REPLAY_CHANNEL_REPLAY_SNAPSHOT_INFO = 12,
    REPLAY_CHANNEL_REPLAY_SNAPSHOT_DATA = 13,
    REPLAY_CHANNEL_INPUT_TIMING = 14,
    REPLAY_CHANNEL_ONLINE_DATA = 15,
    REPLAY_NUM_CHANNELS = 16,
};

/// One entry of a Juice replay stream: channel, size and data.
struct ReplayEntry
{
    int ChannelNumber;
    int DataSize;
    unsigned int Data;
};

/// Juice replay state: capture/playback flags, channel masks and file position.
struct ReplaySettings
{
    bool IsPlayingback;
    bool IsCapturing;
    bool ModeNormal;
    bool ModeDebug;
    bool ModeIgnoreError;
    int RecordMask;
    int VerifyMask;
    int OverWriteMask;
    int FileSize;
    int CurrentPos;
};

/// State of a Juice replay segment.
enum SegmentState
{
    IDLE = 0,
    RECORDING = 1,
    PLAYING = 2,
};

/// Juice remote gamepad buttons and analog axes.
enum eJuiceButtonNames
{
    JUICEPAD_DPADUP = 1,
    JUICEPAD_DPADDOWN = 2,
    JUICEPAD_DPADLEFT = 3,
    JUICEPAD_DPADRIGHT = 4,
    JUICEPAD_BUTTON1 = 5,
    JUICEPAD_BUTTON2 = 6,
    JUICEPAD_BUTTON3 = 7,
    JUICEPAD_BUTTON4 = 8,
    JUICEPAD_BUTTONL1 = 9,
    JUICEPAD_BUTTONL2 = 10,
    JUICEPAD_BUTTONL3 = 11,
    JUICEPAD_BUTTONR1 = 12,
    JUICEPAD_BUTTONR2 = 13,
    JUICEPAD_BUTTONR3 = 14,
    JUICEPAD_BUTTONSTART = 15,
    JUICEPAD_BUTTONSELECT = 16,
    JUICEPAD_LEFTANALOG_UPDOWN = 17,
    JUICEPAD_LEFTANALOG_LEFTRIGHT = 18,
    JUICEPAD_RIGHTANALOG_UPDOWN = 19,
    JUICEPAD_RIGHTANALOG_LEFTRIGHT = 20,
    LAST_BUTTON = 21,
};

/// Juice remote gamepad analog directions, split per direction (continues eJuiceButtonNames).
enum eJuiceButtonNamesExtended
{
    JUICEPAD_LEFTANALOG_UP = 17,
    JUICEPAD_LEFTANALOG_LEFT = 18,
    JUICEPAD_RIGHTANALOG_UP = 19,
    JUICEPAD_RIGHTANALOG_LEFT = 20,
    JUICEPAD_LEFTANALOG_DOWN = 21,
    JUICEPAD_LEFTANALOG_RIGHT = 22,
    JUICEPAD_RIGHTANALOG_DOWN = 23,
    JUICEPAD_RIGHTANALOG_RIGHT = 24,
    LAST_BUTTON_EXTENDED = 25,
};

/// Juice remote gamepad slots.
enum eJuicePadNum
{
    JUICEPAD1 = 0,
    JUICEPAD2 = 1,
    JUICEPAD3 = 2,
    JUICEPAD4 = 3,
    LAST_PAD = 4,
};

/// Juice monkey (random input) test mode.
enum eMonkeyState
{
    MONKEY_RANDOM = 0,
    MONKEY_SEQUENTIAL = 1,
};

/// State of one Juice remote gamepad: button bits, analog values and the script button hold tables.
struct tJuicePad
{
    unsigned int mButtons;
    float mButtonVal[32];
    int mScriptButtonHoldTable[32];
    float mScriptButtonHoldValueTable[32];
};

/// Status, size, mode and type of a remote file on the Juice server.
struct tJuiceRemoteFileInfo
{
    JuiceFileStatus mRemoteFileStatus;
    int mRemoteFileSize;
    JuiceFileMode mRemoteFileMode;
    JuiceFileType mRemoteFileType;
};

/// MSVC thread naming record (raised with exception 0x406D1388 so the debugger names the thread).
struct tagTHREADNAME_INFO
{
    unsigned long dwType;
    const char *szName;
    unsigned long dwThreadID;
    unsigned long dwFlags;
};

} // namespace Juice

#endif // JUICE_INIREADER_H
