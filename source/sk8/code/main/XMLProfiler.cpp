// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::XmlProfiler: captures the profile events of a number of frames into XML files
/// (d:\Profile-<thread>-<nnn>.xml), with the job manager's profile when job capture is enabled.

#include "xmlprofiler.h"

#include "anim/animtree/attribute.h"
#include "input/inputsk8.h"
#include "job/jobmanager.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/graphicsman.h"
#include "render/renderman.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/xml/xmlfiledevice.h"

namespace Sk8 {

const char *kProfilesElement = "Profiles";
const char *kProfileElement = "Profile";
const char *kInfoElement = "Info";
const char *kChannelsElement = "Channels";
const char *kChannelElement = "Channel";
const char *kEventsElement = "Events";
const char *kEventElement = "Event";
const char *kEventEnter = "Enter";
const char *kEventLeave = "Leave";
const char *kEventMarker = "Marker";
const char *kAppHome = "d:\\";

/**
  \brief The type attribute of an event.
  \param event  The event type.
  \return       "Enter", "Leave" or "Marker"; "Enter" for an unknown type.
*/
// 0x82BEDD68
#line 40
const char *GetEventType(Profile::Event event)
{
    switch (event)
    {
    case Profile::Event_Enter:
        return kEventEnter;
    case Profile::Event_Leave:
        return kEventLeave;
    case Profile::Event_Marker:
        return kEventMarker;
    default:
        break;
    }
    return kEventEnter;
}

typedef SingletonHolder<Job::cJobManager, DynamicMemorySingletonTypeTraits<Job::cJobManager> > JobManagerHolder;

/// Whether a capture also records the job manager's profile (Debug menu).
// 0x84174E10: dynamic initializer
#line 64
static cVarBoolRef kbEnableJobCapture("Debug", "kbEnableJobCapture", "Enable Job Profiling", true, NULL);

/**
  \brief Copies a scope name for use in an XML attribute: '<' and '>' (template arguments) become '('
         and ')'.
  \param nameIn   The name.
  \param nameOut  The copy.
  \param length   Size of nameOut, terminator included; longer names are cut.
*/
// 0x82BEDDB0
#line 67
void RemoveInvalidCharacters(const char *nameIn, char *nameOut, unsigned int length)
{
    // count includes the terminator.
    for (unsigned int count = 1; *nameIn != '\0' && count < length; ++nameIn, ++nameOut, ++count)
    {
        switch (*nameIn)
        {
        case '<':
            *nameOut = '(';
            break;
        case '>':
            *nameOut = ')';
            break;
        default:
            *nameOut = *nameIn;
        }
    }
    *nameOut = '\0';
}

/**
  \brief Same as RemoveInvalidCharacters.
  \param nameIn   The name.
  \param nameOut  The copy.
  \param length   Size of nameOut.
*/
// 0x82BEDE40
#line 87
void FixUpName(const char *nameIn, char *nameOut, unsigned int length)
{
    // Lines 89-109 hold no code in the binary.
#line 110
    RemoveInvalidCharacters(nameIn, nameOut, length);
}

/**
  \brief Constructs the profiler of a thread.
  \param threadName  Name of the thread (the profiler's name, used in the capture file name).
  \param draw        Whether it draws its prompt.
  \param capture     Whether it starts capturing (one frame) at once.
*/
// 0x82C094D8
#line 120
XmlProfiler::XmlProfiler(const char *threadName, bool draw, bool capture)
    : BaseProfiler(threadName, draw), mCapturing(capture), mFramesToCapture(1), mUIFrames(1) {
}

/**
  \brief While capturing, writes the frame's events out; the capture ends after mFramesToCapture frames.
  \param events  The profile events of the frame.
*/
// 0x82C05730
#line 127
void XmlProfiler::AnalyzeImpl(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events)
{
    if (!mCapturing)
    {
        return;
    }

    XCORE_ASSERT(mFramesToCapture > 0);
    WriteProfileData(events);

    --mFramesToCapture;
    mCapturing = mFramesToCapture > 0;
    if (!mCapturing)
    {
        mFramesToCapture = 1;
    }
}

/**
  \brief Writes one frame's profile to its own XML file: info, channels and events, then the job
         manager's profile over the frame's time span when job capture is enabled.
  \param events  The profile events of the frame.
*/
// 0x82C01490
#line 147
void XmlProfiler::WriteProfileData(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events)
{
    const int frameNr = GetNextFrame();
    xcore::ConsolePrintFunction("XmlProfiler: Writing out profile data [%d]\n", frameNr);
    char filename[256];
    rw::core::stdc::Snprintf(filename, sizeof(filename), "%sProfile-%s-%03d.xml", kAppHome, GetName(), frameNr);
    Xml::WriterOutputFile xmlWriterOutputFile(filename);

    if (xmlWriterOutputFile.IsOpen())
    {
        rw::core::xml::Writer writer(&xmlWriterOutputFile, 5);


        writer.StartDocument();

        writer.StartElement(kProfilesElement, NULL, 0);

        writer.StartElement(kProfileElement, NULL, 0);

        WriteInfo(writer, frameNr);
        WriteChannels(writer);
        WriteEvents(writer, events);

        writer.EndElement(kProfileElement);

        if (kbEnableJobCapture)
        {
            // The job manager writes the jobs that ran during this frame: from the frame's first
            // event to its last one, in time base ticks (the Ticks channel of the events' counter
            // samples). Its profile goes into the Profiles element after this thread's Profile.




            JobManagerHolder::Get().DumpProfile(writer, events.EventBegin()->GetData().GetChannel(Profile::Channel_Ticks), (events.EventEnd() - 1)->GetData().GetChannel(Profile::Channel_Ticks));
        }
        writer.EndElement(kProfilesElement);
        writer.EndDocument();
    }
}

/**
  \brief Writes the Info element: thread name, time base frequency (ticks per second) and frame number.
  \param writer   The XML writer.
  \param frameNr  The frame number.
*/
// 0x82BEDE48
#line 189
void XmlProfiler::WriteInfo(rw::core::xml::Writer &writer, int frameNr)
{
    char frequency[256];
    char frame[256];
    rw::core::stdc::Snprintf(frequency, sizeof(frequency), "%u", Profile::Counter::GetFrequency());


    rw::core::stdc::Snprintf(frame, sizeof(frame), "%u", frameNr);

    rw::core::xml::Attribute attribute[3];
    attribute[0].Set("thread", GetName());
    attribute[1].Set("frequency", frequency);
    attribute[2].Set("frame", frame);

    writer.StartElement(kInfoElement, attribute, 3);
    writer.EndElement(kInfoElement);
}

/**
  \brief Writes the Channels element: the channel count and one Channel element (index and name) per
         counter channel.
  \param writer  The XML writer.
*/
// 0x82BEDF38
#line 209
void XmlProfiler::WriteChannels(rw::core::xml::Writer &writer)
{
    char channelCount[256];
    rw::core::stdc::ConvertIToA(Profile::Channel_Count, channelCount, 10);
    rw::core::xml::Attribute attributes[2];
    attributes[0].Set("count", channelCount);

    writer.StartElement(kChannelsElement, attributes, 1);

    for (int i = 0; i < Profile::Channel_Count; ++i)
    {
        char channelIndex[256];
        rw::core::stdc::ConvertIToA(i, channelIndex, 10);

        attributes[0].Set("index", channelIndex);
        attributes[1].Set("name", Profile::GetChannelName(Profile::Channel(i)));
        writer.StartElement(kChannelElement, attributes, 2);
        writer.EndElement(kChannelElement);
    }

    writer.EndElement(kChannelsElement);
}

/**
  \brief Writes the Events element: the event count and one Event element per event (scope name,
         file and line except for leave events, type, and one channel-<n> attribute per counter
         channel).
  \param writer  The XML writer.
  \param events  The profile events of the frame.
*/
// 0x82BFABF0
#line 234
void XmlProfiler::WriteEvents(rw::core::xml::Writer &writer, const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events)
{
    typedef Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle>::EventData EventData;

    char eventCount[256];
    rw::core::stdc::ConvertIToA(events.EventEnd() - events.EventBegin(), eventCount, 10);

    // The frame's size suggests 64 attributes; an event uses at most 4 + Profile::Channel_Count.
    rw::core::xml::Attribute attributes[64];
    attributes[0].Set("count", eventCount);

    writer.StartElement(kEventsElement, attributes, 1);

    for (const EventData *event = events.EventBegin(), *eventEnd = events.EventEnd(); event != eventEnd; ++event)
    {
        char name[512];
        RemoveInvalidCharacters(event->GetID().GetName(), name, sizeof(name));

        char strLine[32];
        char channelIndex[Profile::Channel_Count][256];
        char channelValue[Profile::Channel_Count][256];

        int attributeCount = 0;
        attributes[attributeCount++].Set("name", name);

        // A leave event has the same file and line as its enter event.
        if (event->GetType() != Profile::Event_Leave)
        {
            attributes[attributeCount++].Set("file", event->GetID().GetFile());

            rw::core::stdc::ConvertIToA(event->GetID().GetLine(), strLine, 10);
            attributes[attributeCount++].Set("line", strLine);
        }

        attributes[attributeCount++].Set("type", GetEventType(event->GetType()));

        for (int channel = 0; channel < Profile::Channel_Count; ++channel)
        {
            rw::core::stdc::Snprintf(channelIndex[channel], sizeof(channelIndex[channel]), "channel-%d", channel);
            rw::core::stdc::Snprintf(channelValue[channel], sizeof(channelValue[channel]), "%u",
                                     event->GetData().GetChannel(Profile::Channel(channel)));
            attributes[attributeCount++].Set(channelIndex[channel], channelValue[channel]);
        }

        writer.StartElement(kEventElement, attributes, attributeCount);
        writer.EndElement(kEventElement);
    }

    writer.EndElement(kEventsElement);
}

/**
  \brief Unless capturing, draws the capture prompt with the frame count.
*/
// 0x82C05808
#line 291
void XmlProfiler::DrawImpl()
{
    if (!mCapturing)
    {
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);

        Render::cFont *font = Render::GfxMan->fontMan->GetDebugFont();
        font->SetColor(xcore::tRGBA::kGreen);
        font->CenterTextf(640.0f, 360.0f, "Press R3 to capture %s. Number of frames %d (dpad-up/down to change) ",
                          GetName(), mUIFrames);
    }
}

/**
  \brief Starts capturing frames; the job manager captures too when job capture is enabled.
  \param numframes  Number of frames to capture.
*/
// 0x82BFAF20
#line 308
void XmlProfiler::StartCaptureImpl(int numframes)
{
    // The job manager follows the job capture setting.
    mFramesToCapture = numframes;
    mCapturing = true;

    JobManagerHolder::Get().EnableCapture(kbEnableJobCapture);

}

/**
  \brief Unless capturing: R3 starts a capture of mUIFrames frames; the profiler's next/previous
         child inputs (d-pad) change mUIFrames (at least 1).
  \param input  The pad input of the profiler.
*/
// 0x82BEE078
#line 320
void XmlProfiler::InputImpl(Input::InputSK8 *input)
{
    // No changes while a capture runs.
    if (mCapturing)
    {
        return;
    }

    if (input->getRightAnalogStickButtonPressedValue())
    {
        StartCaptureImpl(mUIFrames);
    }
    else if (input->getProfileNextChildValue())
    {
        --mUIFrames;
        if (mUIFrames < 1)
        {
            mUIFrames = 1;
        }
    }
    else if (input->getProfilePrevChildValue())
    {
        ++mUIFrames;
    }
}

/**
  \brief The number of the next capture file of the calling thread (each thread counts its own).
  \return  1 for the first file.
*/
// 0x82BEE1D0
#line 348
int XmlProfiler::GetNextFrame()
{
    static __declspec(thread) int sNextFrame;  // thread-local: each profiled thread numbers its own files
    return ++sNextFrame;
}

} // namespace Sk8
