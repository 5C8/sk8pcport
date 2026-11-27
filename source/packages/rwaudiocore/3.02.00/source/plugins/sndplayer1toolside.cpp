// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SndPlayer1: the sample player plug-in's tool-side description.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names a toolside file for every plug-in (rwaudiocore 4.04.00, sndplayer1toolside.cpp);
/// GetPlugInDescToolSide is the last of the plug-in's code in its emission run, and the tool-side descriptions are the
/// last of its data (.data 0x8447C220-0x8447C2E3 and the 27-entry parameter array at 0x8447CC00-0x8447D10F, which
/// the compiler placed with the other large aggregates at the end of the library's .data; its strings come in
/// reverse entry order, after PlayHandler's literals). Moved here from sndplayer1.cpp by strip103 (moved as written
/// by strip44).

#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Members of the ExpelMode enumeration (PlayParams::expelMode).
static EnumMemberDesc sExpelModeEnumMemberDesc[] =
{
    {
        "EXPELMODE_LIVE",
        "Live",
        "This value indicates the Voice the SndPlayer1 PlugIn is inserted on should remain alive. The SndPlayer1 "
        "will remain available to accept more sample requests, or it will continue playing any remaining sample "
        "requests in the queue.",
        0
    },
    {
        "EXPELMODE_DIE",
        "Die",
        "This value indicates the Voice the SndPlayer1 PlugIn is inserted on will be expelled when the sample "
        "request naturally finishes playing.\n\nWhen a Voice is expelled it becomes unavailable for further "
        "playback or manipulation of audio. In other words EXPELMODE_DIE should be used when SndPlayer1 Voices are "
        "expected to be created, play a sample, and then die. This might be the preferred method of using the "
        "SndPlayer1 for one-shot sound effects. See rw::audio::core::Voice::IsExpelled() for more details on what "
        "happens to a Voice when expelled.",
        1
    }
};

/// The ExpelMode enumeration.
static EnumDesc sExpelModeEnumDesc =
{
    "ExpelMode",
    "The ExpelMode is used to indicate the action that should be taken when a sample request naturally finishes "
    "playing.",
    2,
    sExpelModeEnumMemberDesc
};

/// Members of the Boolean enumeration.
static EnumMemberDesc sBooleanEnumMemberDesc[] =
{
    {
        "BOOLEAN_FALSE",
        "False",
        "False.",
        0
    },
    {
        "BOOLEAN_TRUE",
        "True",
        "True.",
        1
    }
};

/// The Boolean enumeration.
static EnumDesc sBooleanEnumDesc =
{
    "Boolean",
    "The Boolean enum indicates true or false. ",
    2,
    sBooleanEnumMemberDesc
};

/// Tool-side descriptions of the constructor parameter, the attributes and the events' parameters (the order of
/// sParameterDescRunTime).
ParameterDescToolSide SndPlayer1::sParameterDescToolSide[] =
{
    {
        "maxRequests",
        "Max queue requests",
        "Defines the maximum amount of requests that can be present in the playback queue at one time.\n\nA small "
        "amount of memory is set aside for each possible request. Setting maxRequests to a smaller number is "
        "therefore more efficient.",
        "N/A",
        1.0, 1.0, 20.0,
        NULL
    },
    {
        "ATTRIBUTE_GETCURRENTREQUEST",
        "Current request",
        "Indicates the handle of the currently playing request.\n\nRequest handles are issued by the Play event. "
        "The handles are issued as floats, and the next handle issued will always be greater than any previous "
        "handles issued.\n\nGiven the ascending nature of the handles, several things may be determined given a "
        "handle to a request:\n   - If the currentRequest handle is greater than your handle,\n     your request "
        "has finished playing or failed to play and has\n     exited the queue.\n   - If the currentRequest is "
        "less than your handle, then your\n     request has either failed to queue properly or has yet to\n     "
        "play.\n   - If the currentRequest is equal to your handle, then either:\n       - Your request has "
        "finished playing but there is nothing\n         else to play. In this case the GETSAMPLELENGTH "
        "attribute\n         will be set to 0.0.\n       - If the GETSAMPLELENGTH attribute is not set to 0.0,\n   "
        "      then your request is currently playing.\n\nNote that if you wish to release the Voice after it has "
        "played a sample by detecting it is over by looking at the value of this attribute, then special care must "
        "be taken to prevent cutting off the sample playback prematurely. rw::audio::core::Voice::IsExpelled() is "
        "the preferred method for determining if samples have finished playing, see its documentation and the "
        "documentation for rw::audio::core::Voice::GetDecayTime() to understand the pitfalls surrounding this "
        "issue.\n\n",
        "N/A",
        0.0, 0.0, 4194304.0,
        NULL
    },
    {
        "ATTRIBUTE_GETSAMPLEPOSITION",
        "Sample position",
        "This attribute indicates the current playback position of the actively playing sample. The units are in "
        "seconds.\n\nFor looped samples, the position will move back to the starting loop point each time the loop "
        "section is played.\n\nIf the sample position value will be used for attempting near sample accurate "
        "synchronization, the documentation for rw::audio::core::System::AddTimer() should be referred to for "
        "details on how to achieve it.\n\nNote the request may have finished playing, this should be detected "
        "before using the result (see SndPlayer1::ATTRIBUTE_GETCURRENTREQUEST for details on how to detect if a "
        "request is finished).",
        "seconds",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "ATTRIBUTE_GETSAMPLELENGTH",
        "Sample length",
        "This attribute indicates the total length of the actively playing sample. The units are in seconds.\n\nIf "
        "the length and current sample position are known, the time remaining to play in the sample can be derived "
        "from them.\n\nFor looped samples, the length of the sample is truncated to the loop end point, since the "
        "lead-out section of the looped sample can never play.\n\nNote the request may have finished playing, this "
        "should be detected before using the result (see GETCURRENTREQUEST for details on how to detect if a "
        "request is finished.",
        "seconds",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "startTime",
        "Start time",
        "This parameter can be used to trigger the starting of sample playback at an exact point in time with "
        "sample accuracy. The units are in seconds, and are not relative.\n\nTo trigger starting of a sample in "
        "the future, first obtain the current system time from rw::audio::core::System::GetTime(), and then add "
        "how many seconds in the future you want the sound to be triggered at to the system time.\n\nIf startTime "
        "values less than the current system time are encountered, the request will play without any delay as soon "
        "as all previous requests finish playing. A value of 0.0 will always play the sample as soon as "
        "possible.\n\nThe startTime is applied to all requests, even if they are queued up behind each other. When "
        "the current request finishes playing, the next request's startTime is evaluated, and the sample will "
        "either stitch directly to the end of the previous request if the startTime was less than the current "
        "system time at that point, or the sample will wait until the system time reaches it's start time. Note "
        "that the startTime will never force a request to prematurely interrupt a request ahead of it in the "
        "queue.\n\nIf playback needs to be scheduled in the near future (e.g. the next few hundred milliseconds), "
        "then the Play event should be called from a RWAudioCore timer callback. This will ensure that your code "
        "is called in a timely manner before the system time has a chance to pass you by.\n\nNote that although "
        "the startTime is specified with very high precision that allows sample accurate results, rounding errors "
        "may occur in some cases that could cause the sample number to be off by 1 sample from where the desired "
        "results are. This would most often be a problem if attempting to start a new sample relative to another "
        "sample that is playing and being pitched, as the other sample position will be located at a fractional "
        "position within a single sampling point, due to the nature of resampling. If possible, the stitching "
        "mechanism provided by queueing samples one after another in a single SndPlayer1 instance should be used "
        "if seamless stitching is required.",
        "seconds",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "streamFileOffset",
        "Stream file offset",
        "If the SndPlayer1 sample asset to be played is of type stream or gigastream, then this parameter "
        "specifies the location of the stream portion of the asset (.SNS) as a byte offset within the file "
        "specified by the pStreamFilePath parameter.\n\nIf the sample is of type RAM (not streamed in any way), "
        "then this parameter should be set to zero.\n\nNote that if the sample asset is of type gigastream, there "
        "may not be an accompanying stream portion for the asset. This will happen if the giga-sample was shorter "
        "than the sample data required to be present in RAM. In this case the stream file offset parameter is "
        "ignored.\n\n",
        "bytes",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "pStreamFilePath",
        "Stream path",
        "Should point to a C string representing the path and name of the disc resident portion of the sample file "
        "that will be streamed.\n\nThe memory containing the string will not be referenced by the SndPlayer1 after "
        "the Play event is called.\n\nThe string should only be provided if there is a disc resident portion "
        "available for the given SndPlayer sample file. This portion of the file will only exist if the sample was "
        "targeted for streaming or if it is a gigasample. The pointer should be set to NULL if no disc resident "
        "portion is available.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "pRamData",
        "Pointer to RAM sample",
        "This parameter should point to the RAM resident portion of the SndPlayer sample file loaded into memory. "
        "Every SndPlayer sample file requires a RAM resident portion of the file, so this parameter must always be "
        "correctly set.\n\nThe block of memory pointed to must not be modified while the sample is being played. "
        "If a SndPlayer1 instance is actively playing a sample or has a sample queued and it wishes to free up the "
        "block of memory it sits it, it is not sufficient to simply call the SndPlayer1's Stop event or the "
        "PlugIn's Release() method and then immediately remove the sample data. The Stop event is asynchronous, "
        "therefore the sample data will continue to be referenced by RWAudioCore for a short period of time after "
        "the call to Stop. To ensure the sample data is no longer in use, wait until the Stop command has been "
        "processed. This can be guaranteed by using the rw::audio::core::System::IsCommandComplete() mechanism.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "streamPoolGuid",
        "StreamPool GUID",
        "This parameter identifies which rw::audio::core::StreamPool the request will play from if it was a sample "
        "of type stream or gigastream.\n\nThe GUID is an unsigned int, and should match a GUID value that was used "
        "when game code called rw::audio::core::StreamPool::CreateInstance(). It is suggested that the GUIDs are "
        "defined as four character codes which represent the type of playback assigned to a StreamPool, e.g. "
        "\"SPCH\", \"SFX\", \"AMBI\", or whatever makes sense.\n\nIf there is no rw::audio::core::StreamPool with "
        "a matching GUID, the request will not play. The request may also not play if it is not of a higher "
        "priority than a StreamPool's current set of stream instances.\n\nIf the sample is not of type stream or "
        "gigastream, the streamPoolGuid parameter is ignored.\n\n",
        "N/A",
        0.0, 0.0, 4294967295.0,
        NULL
    },
    {
        "expelMode",
        "Expel mode",
        "This parameter determines what happens to the Voice when the SndPlayer1 finishes playing the "
        "request.\n\nThe Voice which the SndPlayer1 is plugged into can either be kept alive or \"expelled\" "
        "(killed) when the request is finished.\n\nWhen a Voice is expelled, it and all the plugins on it are no "
        "longer useable, but they are not released.\n\nIf a Voice is expelled, it must still be released by it's "
        "owner using rw::audio::core::Voice::Release().\n\nYou can check if a Voice has been expelled using "
        "rw::audio::core::Voice::IsExpelled().\n\nNote that other PlugIns besides the SndPlayer1 may expel the "
        "Voice (prioritization, 3D panners, etc.), so looking for the IsExpelled() signal is a convenient way of "
        "testing for a Voice being shut down.",
        "N/A",
        0.0, 0.0, 1.0,
        &sExpelModeEnumDesc
    },
    {
        "requestHandle",
        "Request handle",
        "This is an output parameter used to give the caller a handle to the request that was submitted with the "
        "Play event. The request handle may be used to track the status of the request.\n\nThe SndPlayer1 "
        "communicates information back through various attributes concerning which request is playing, and where "
        "playback is within the request. The request handle returned here can be matched with this information to "
        "track the request. See the GETCURRENTREQUEST attribute for details on how to use the request handle "
        "information.",
        "N/A",
        0.0, 0.0, 4194304.0,
        NULL
    },
    {
        "requestHandle",
        "Request handle",
        "This is an input parameter used to specify the request handle (returned from the EVENT_PLAY event) of the "
        "request that the user would like to enquire about. ",
        "N/A",
        0.0, 0.0, 4194304.0,
        NULL
    },
    {
        "isRequestDone",
        "Is Request Done",
        "This is an output parameter used to indicate whether the specified request is \"Done\" or not.",
        "N/A",
        0.0, 0.0, 1.0,
        &sBooleanEnumDesc
    },
    {
        "requestHandle",
        "Request handle",
        "This is an input parameter used to specify the request handle (returned from the EVENT_PLAY event) of the "
        "request that the user would like to enquire about. ",
        "N/A",
        0.0, 0.0, 4194304.0,
        NULL
    },
    {
        "streamBytesBuffered",
        "Stream Bytes Buffered",
        "This is the amount in bytes that has been streamed in of the request. Note that only data that is read in "
        "from a stream is counted, so the in-ram portion of gigasamples and ram samples is not counted in this "
        "value.",
        "bytes",
        0.0, 0.0, 4194304.0,
        NULL
    },
    {
        "isFullyBuffered",
        "Is Fully Buffered",
        "This is an output parameter used to indicate whether the specified request is \"Fully\" buffered or not. "
        "\n\nA request is said to be \"fully\" buffered when no more data can be read in. For example, if a file "
        "of 512KB is being streamed in, but the streamer only has space to read in the first 128KB, then it will "
        "be fully buffered when 128KB has been read, and this value will return BOOLEAN_TRUE. \n\n",
        "N/A",
        0.0, 0.0, 1.0,
        &sBooleanEnumDesc
    },
    {
        "newStartTime",
        "New Start time",
        "This parameter can be used to trigger the starting of sample playback at an exact point in time with "
        "sample accuracy. The units are in seconds, and are not relative.\n\nTo trigger starting of a sample in "
        "the future, first obtain the current system time from rw::audio::core::System::GetTime(), and then add "
        "how many seconds in the future you want the sound to be triggered at to the system time.\n\nThis "
        "parameter is analogous to PlayParams::startTime, but allows the user to modify the value used after "
        "EVENT_PLAY has been triggered.\n\n",
        "seconds",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "requestHandle",
        "Request handle",
        "This is an input parameter used to specify the request handle (returned from the EVENT_PLAY event) of the "
        "request that the user would like to modify the start time of. ",
        "N/A",
        0.0, 0.0, 4194304.0,
        NULL
    },
    {
        "startTime",
        "Start time",
        "This parameter can be used to trigger the starting of sample playback at an exact point in time with "
        "sample accuracy. The units are in seconds, and are not relative.\n\nTo trigger starting of a sample in "
        "the future, first obtain the current system time from rw::audio::core::System::GetTime(), and then add "
        "how many seconds in the future you want the sound to be triggered at to the system time.\n\nIf startTime "
        "values less than the current system time are encountered, the request will play without any delay as soon "
        "as all previous requests finish playing. A value of 0.0 will always play the sample as soon as "
        "possible.\n\nThe startTime is applied to all requests, even if they are queued up behind each other. When "
        "the current request finishes playing, the next request's startTime is evaluated, and the sample will "
        "either stitch directly to the end of the previous request if the startTime was less than the current "
        "system time at that point, or the sample will wait until the system time reaches it's start time. Note "
        "that the startTime will never force a request to prematurely interrupt a request ahead of it in the "
        "queue.\n\nIf playback needs to be scheduled in the near future (e.g. the next few hundred milliseconds), "
        "then the Play event should be called from a RWAudioCore timer callback. This will ensure that your code "
        "is called in a timely manner before the system time has a chance to pass you by.\n\nNote that although "
        "the startTime is specified with very high precision that allows sample accurate results, rounding errors "
        "may occur in some cases that could cause the sample number to be off by 1 sample from where the desired "
        "results are. This would most often be a problem if attempting to start a new sample relative to another "
        "sample that is playing and being pitched, as the other sample position will be located at a fractional "
        "position within a single sampling point, due to the nature of resampling. If possible, the stitching "
        "mechanism provided by queueing samples one after another in a single SndPlayer1 instance should be used "
        "if seamless stitching is required.",
        "seconds",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "streamFileOffset",
        "Stream file offset",
        "If the SndPlayer1 sample asset to be played is of type stream or gigastream, then this parameter "
        "specifies the location of the stream portion of the asset (.SNS) as a byte offset within the file "
        "specified by the pStreamFilePath parameter.\n\nIf the sample is of type RAM (not streamed in any way), "
        "then this parameter should be set to zero.\n\nNote that if the sample asset is of type gigastream, there "
        "may not be an accompanying stream portion for the asset. This will happen if the giga-sample was shorter "
        "than the sample data required to be present in RAM. In this case the stream file offset parameter is "
        "ignored.\n\n",
        "bytes",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "seekTime",
        "Seek time",
        "Used to indicate where playback should begin within the given asset.Times are given relative to the start "
        "of the sample.  For example, if the given SndPlayer asset is 4.0 seconds long, then passing a value of "
        "2.0 will skip the first half of the asset and only play back the last half of the file\n\nIn order for "
        "seeking to work efficiently at runtime a seek table is required when a non-zero seek time is indicated. "
        "See the pSeekTable parameter.\n\n",
        "seconds",
        0.0, 0.0, 2251799813685248.0,
        NULL
    },
    {
        "pStreamFilePath",
        "Stream path",
        "Should point to a C string representing the path and name of the disc resident portion of the sample file "
        "that will be streamed.\n\nThe memory containing the string will not be referenced by the SndPlayer1 after "
        "the Play event is called.\n\nThe string should only be provided if there is a disc resident portion "
        "available for the given SndPlayer sample file. This portion of the file will only exist if the sample was "
        "targeted for streaming or if it is a gigasample. The pointer should be set to NULL if no disc resident "
        "portion is available.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "pRamData",
        "Pointer to RAM sample",
        "This parameter should point to the RAM resident portion of the SndPlayer sample file loaded into memory. "
        "Every SndPlayer sample file requires a RAM resident portion of the file, so this parameter must always be "
        "correctly set.\n\nThe block of memory pointed to must not be modified while the sample is being played. "
        "If a SndPlayer1 instance is actively playing a sample or has a sample queued and it wishes to free up the "
        "block of memory it sits it, it is not sufficient to simply call the SndPlayer1's Stop event or the "
        "PlugIn's Release() method and then immediately remove the sample data. The Stop event is asynchronous, "
        "therefore the sample data will continue to be referenced by RWAudioCore for a short period of time after "
        "the call to Stop. To ensure the sample data is no longer in use, wait until the Stop command has been "
        "processed. This can be guaranteed by using the rw::audio::core::System::IsCommandComplete() mechanism.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "pSeekTable",
        "Pointer to seek table",
        "This parameter should point to the seek table file (.sek). loaded into memory.  This parameter is "
        "optional unless a seek time has been specified.\n\nNote: This table must remain resident in memory at "
        "least until playback of the asset has started.  It is recommended that users adopt the simplest and "
        "safest way to ensure this by reclaiming the memory only after playback has completed.  Using the "
        "rw::audio::core::System::IsCommandComplete() mechanism after a stop or release is sufficient.",
        "N/A",
        0.0, 0.0, 0.0,
        NULL
    },
    {
        "streamPoolGuid",
        "StreamPool GUID",
        "This parameter identifies which rw::audio::core::StreamPool the request will play from if it was a sample "
        "of type stream or gigastream.\n\nThe GUID is an unsigned int, and should match a GUID value that was used "
        "when game code called rw::audio::core::StreamPool::CreateInstance(). It is suggested that the GUIDs are "
        "defined as four character codes which represent the type of playback assigned to a StreamPool, e.g. "
        "\"SPCH\", \"SFX\", \"AMBI\", or whatever makes sense.\n\nIf there is no rw::audio::core::StreamPool with "
        "a matching GUID, the request will not play. The request may also not play if it is not of a higher "
        "priority than a StreamPool's current set of stream instances.\n\nIf the sample is not of type stream or "
        "gigastream, the streamPoolGuid parameter is ignored.\n\n",
        "N/A",
        0.0, 0.0, 4294967295.0,
        NULL
    },
    {
        "expelMode",
        "Expel mode",
        "This parameter determines what happens to the Voice when the SndPlayer1 finishes playing the "
        "request.\n\nThe Voice which the SndPlayer1 is plugged into can either be kept alive or \"expelled\" "
        "(killed) when the request is finished.\n\nWhen a Voice is expelled, it and all the plugins on it are no "
        "longer useable, but they are not released.\n\nIf a Voice is expelled, it must still be released by it's "
        "owner using rw::audio::core::Voice::Release().\n\nYou can check if a Voice has been expelled using "
        "rw::audio::core::Voice::IsExpelled().\n\nNote that other PlugIns besides the SndPlayer1 may expel the "
        "Voice (prioritization, 3D panners, etc.), so looking for the IsExpelled() signal is a convenient way of "
        "testing for a Voice being shut down.",
        "N/A",
        0.0, 0.0, 1.0,
        &sExpelModeEnumDesc
    },
    {
        "requestHandle",
        "Request handle",
        "This is an output parameter used to give the caller a handle to the request that was submitted with the "
        "Play event. The request handle may be used to track the status of the request.\n\nThe SndPlayer1 "
        "communicates information back through various attributes concerning which request is playing, and where "
        "playback is within the request. The request handle returned here can be matched with this information to "
        "track the request. See the GETCURRENTREQUEST attribute for details on how to use the request handle "
        "information.",
        "N/A",
        0.0, 0.0, 4194304.0,
        NULL
    }
};

/// Tool-side descriptions of the events.
EventDescToolSide SndPlayer1::sEventDescToolSide[] =
{
    {
        "EVENT_PLAY",
        "PlayParams",
        "Play",
        "The play event allows SndPlayer sample files to be played.\n\nThe Play event is asynchronous, meaning any "
        "output attributes the SndPlayer1 supports will not be immediately updated to reflect the new state of the "
        "SndPlayer1.\n\nNote that any sample requests with loop points in them will prevent subsequent requests "
        "from playing properly since a looping sample will never end (unless stopped with "
        "rw::audio::core::SndPlayer1::EVENT_STOP). Due to other internal implementation details queuing further "
        "requests while a looping sample is in the queue is forbidden. An assert will be generated if such an "
        "attempt is made.\n\nNote: This event is still supported but has been deprecated in favor of the "
        "EVENT_PLAY1 event which also allows seeking. New code should use the new event with the new PlayParams1 "
        "struct"
    },
    {
        "EVENT_STOP",
        NULL,
        "Stop",
        "This event will stop all playback and remove all requests from the request queue.\n\nNote that after the "
        "Stop call, the output attributes such as currentRequest are not immediately updated to reflect the "
        "purging of all requests. The Stop event is asynchronous so the attributes will not be updated until it is "
        "processed."
    },
    {
        "EVENT_ISREQUESTDONE",
        "IsRequestDoneParams",
        "Is Request Done",
        "This event indicates whether a request has completed or not. It will return BOOLEAN_TRUE if the request "
        "played to the end, was stopped or failed due to an error.\n\nIt will return BOOLEAN_FALSE if the request "
        "is still to be played. Note that a request which will fail but has not yet reached the front of the queue "
        "will be treated as \"Not Done\" until it is processed, when it will instantly be \"Done\"."
    },
    {
        "EVENT_GETREQUESTBUFFERED",
        "GetRequestBufferedParams",
        "Get Request Buffered",
        "This event reports back the amount of stream data that has been read in from disk for a specific request. "
        "\n\nThe event also returns a boolean value that indicates that the amount buffered is \"as good as it's "
        "going to get\". Any code which is waiting for a specific threshold to be reached before triggering a "
        "request to start should also check this value. Once TRUE has been returned, the situation is not going to "
        "improve so playback should be started.\n\nIt is possible that under certain circumstances this event will "
        "under-report the amount of data, but as long as sensible use is made of isFullyBuffered teams should not "
        "run into trouble. Situations where the event will under-report include when playback is in the middle of "
        "a streamer chunk - the event will report that the whole chunk is still buffered. Also if the request is a "
        "loop with a lead-in section then it is possible that only data for the lead-in will be reported on. In "
        "all cases, isFullyBuffered will still report correctly and should be used by teams in any logic that "
        "determines when to start.\n\nNote that only stream data is reported on - any ram sample or in-ram portion "
        "of a gigasample will be ignored.\n\n"
    },
    {
        "EVENT_MODIFYSTARTTIME",
        "ModifyStartTimeParams",
        "Modify Start Time",
        "This event allows users to modify the start time of a request after queueing it up with "
        "EVENT_PLAY.\n\nThe primary use for this is to allow users to pre-buffer a stream by queueing it up with a "
        "startTime a long way in the future (e.g. currentTime + 1000000 seconds), then checking on its status with "
        "EVENT_GETREQUESTBUFFERED. When the user decides that they are ready to start the stream they can then use "
        "this event to modify the start time to zero, thus triggering the stream to start.\n\nThis event will be "
        "ignored if the previous startTime of the stream has already passed.\n\n"
    },
    {
        "EVENT_PLAY1",
        "PlayParams1",
        "Play",
        "The play event allows SndPlayer sample files to be played.\n\nThe Play event is asynchronous, meaning any "
        "output attributes the SndPlayer1 supports will not be immediately updated to reflect the new state of the "
        "SndPlayer1.\n\nNote that any sample requests with loop points in them will prevent subsequent requests "
        "from playing properly since a looping sample will never end (unless stopped with "
        "rw::audio::core::SndPlayer1::EVENT_STOP). Due to other internal implementation details queuing further "
        "requests while a looping sample is in the queue is forbidden. An assert will be generated if such an "
        "attempt is made. Seeking into giga or looped samples is not supported."
    }
};

/// Tool-side description of the plug-in type.
PlugInDescToolSide SndPlayer1::sPlugInDescToolSide =
{
    "The SndPlayer1 PlugIn is the main player used for game audio sample playback. It efficiently supports "
    "resident RAM samples, streamed samples, gigastream samples, stitched playback, looped samples, sample "
    "accurate starting, up to 64 channels, and multiple compression types.\n\nLooping samples will repeat their "
    "loop section infinitely, there is no lead-out section present which can be triggered.\n\nWhen stitching, the "
    "samples being stitched can be in any format (different sample rates, compression types, number of channels), "
    "and the joining of two samples will still be seamless.\n\nA SndPlayer1 instance will always output a constant "
    "number of channels, but the source sample data may be of any channel configuration. If the source and output "
    "channels do not map 1:1, then a standard fold-up or fold-down will occur if the channel configurations are "
    "standard (1, 2, 4, or 6 channels). If either the sample source or PlugIn output channel configurations are "
    "non-standard, then a simple re-mapping will occur. If there are less source sample channels than output "
    "channels, the remaining output channels will be silent. If there are more source sample channels than output "
    "channels, the left over source sample channels will be dropped.\n\nGigastream formatted samples are those "
    "where a small portion of the beginning of a sample is always stored in RAM, and the rest is stored on media "
    "such as DVD. The idea is to allow a sample to begin with no delay as if it was in RAM, but also allow the "
    "sample to be as long as desired without consuming any RAM besides the small beginning part in RAM. The small "
    "part of the file stored in RAM gives the SndPlayer1 time to retrieve the next portion off of DVD. This means "
    "that the length of sample in RAM must be longer than the length of time it takes to retrieve more data off of "
    "DVD, under all game conditions where heavy stream load is occurring. The amount of sample data in RAM is "
    "chosen at the time the SndPlayer assets are created. You may need to experiment with the length of the data "
    "in RAM, a good starting point is about 1 second of sample data.\n\nSndPlayer1 is one of the few PlugIns that "
    "supports non-standard channel configurations (up to 64). The Route PlugIn can be used to bus selections of "
    "channels to SubMix PlugIns, which can be useful for efficiently streaming layers of interactive music or "
    "ambience. For example, a stream file could be authored that contains 4 intensities of stereo crowd ambience. "
    "The 8 channel SndPlayer1 output can be routed into 4 stereo SubMixes, and then each SubMix Voice can vary its "
    "volume appropriately to cross-fade between the 4 intensities. This approach may use more CPU time than other "
    "approaches, but streaming a single 64 kilobyte/s stream will be far easier on a DVD than streaming 4 16 "
    "kilobyte/s streams. In most cases DVD bandwidth will be far more scarce than CPU bandwidth."
};

/**
  \brief Gives the tool-side description of the plug-in type, linking it and the other tool-side descriptions into the
  run-time description first.
  \return  The description.
*/
// 0x83162488
const PlugInDescToolSide *SndPlayer1::GetPlugInDescToolSide()
{
    sPlugInDescRunTime.pPlugInDescToolSide = &sPlugInDescToolSide;
    PlugInRegistry::RegisterParameterDescToolSide(&sPlugInDescRunTime, sParameterDescToolSide, sEventDescToolSide);
    return &sPlugInDescToolSide;
}

} // namespace core
} // namespace audio
} // namespace rw
