// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Juice::SkatePresManager::JuiceSkatePresManager, the debug drawing set from Juice.

#ifndef JUICE_JUICESKATEPRESMANAGER_H
#define JUICE_JUICESKATEPRESMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicedata.h"
#include "singletons/thecacmanager.h"
namespace Juice {
namespace SkatePresManager {

/// Singleton holding the debug lines and texts Juice scripts add, drawn by the presentation code.
class JuiceSkatePresManager
{
    Juice::Scripting::JuiceDebugDraw mJuiceDebugDraw;

public:
    // 0x82BF87D8
    JuiceSkatePresManager()
    {
    }

    ~JuiceSkatePresManager();

    // 0x82E482E0
    Juice::Scripting::JuiceDebugDraw *GetJuiceDebugDraw()
    {
        return &mJuiceDebugDraw;
    }
};

} // namespace SkatePresManager
} // namespace Juice

#endif // JUICE_JUICESKATEPRESMANAGER_H
