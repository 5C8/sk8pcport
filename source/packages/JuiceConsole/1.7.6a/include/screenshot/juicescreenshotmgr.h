// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceScreenshotMgr: screenshots taken for the Juice server, with the game's event info.

#ifndef SCREENSHOT_JUICESCREENSHOTMGR_H
#define SCREENSHOT_JUICESCREENSHOTMGR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;

/// Singleton processor for the server's screenshot tool: has the game (IExtension) take screenshots
/// on the server's or the game's request and sends the game's current event info (name, outcome,
/// values, image name, coordinates) with them.
class JuiceScreenshotMgr : public Processor
{
    static const int mkEventDataSize = 64;
    char mEventName[mkEventDataSize];
    char mOutcome[mkEventDataSize];
    int mIntValue;
    float mFloatResult;
    char mImageName[mkEventDataSize];
    char mCoordinates[mkEventDataSize];

public:
    static JuiceScreenshotMgr *Instance();

    virtual void ProcessMessage(const int message);

    virtual void Initialize(cJuiceCom *communicator);

    virtual void Update();

    virtual void Disable();

    virtual void SendDebugIP();

    virtual void TakeScreenshot(char *fileName);

    virtual void FinishScreenshot();

    virtual void ScreenshotUnavailable();

private:
    void SendEventInfo();

    JuiceScreenshotMgr();

    virtual ~JuiceScreenshotMgr()
    {
    }
};

} // namespace Juice

#endif // SCREENSHOT_JUICESCREENSHOTMGR_H
