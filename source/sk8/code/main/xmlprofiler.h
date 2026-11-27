// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::XmlProfiler: profiler that captures frames into an XML file.

#ifndef MAIN_XMLPROFILER_H
#define MAIN_XMLPROFILER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "baseprofiler.h"
#include "rw/core/xml/writer.h"

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

/// Profiler (BaseProfiler) that, when a capture is requested (StartCaptureImpl), writes the profile events of the
/// frames to an XML file: info, channels and events per frame (WriteProfileData, WriteInfo, WriteChannels,
/// WriteEvents).
class XmlProfiler : public BaseProfiler
{
    typedef rw::core::xml::Writer XMLWriter;
    volatile bool mCapturing;
    volatile int mFramesToCapture;
    volatile int mUIFrames;

public:
    XmlProfiler(const char *threadName, bool draw, bool capture);

protected:
    virtual void AnalyzeImpl(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events);

    virtual void DrawImpl();

    virtual void InputImpl(Input::InputSK8 *input);

    virtual void StartCaptureImpl(int numframes);

    void WriteProfileData(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events);

    void WriteInfo(rw::core::xml::Writer &writer, int frameNr);

    void WriteChannels(rw::core::xml::Writer &writer);

    void WriteEvents(rw::core::xml::Writer &writer, const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events);

    int GetNextFrame();
};

const char *GetEventType(Profile::Event event);

void RemoveInvalidCharacters(const char *nameIn, char *nameOut, unsigned int length);

void FixUpName(const char *nameIn, char *nameOut, unsigned int length);

// Names of the XML elements the profile capture writes ("Profiles", "Profile", "Info", "Channels", "Channel",
// "Events", "Event"), the event types ("Enter", "Leave", "Marker") and the root path of the capture ("d:\").
extern const char *kProfilesElement;
extern const char *kProfileElement;
extern const char *kInfoElement;
extern const char *kChannelsElement;
extern const char *kChannelElement;
extern const char *kEventsElement;
extern const char *kEventElement;
extern const char *kEventEnter;
extern const char *kEventLeave;
extern const char *kEventMarker;
extern const char *kAppHome;

} // namespace Sk8

#endif // MAIN_XMLPROFILER_H
