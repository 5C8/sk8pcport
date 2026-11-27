// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::JuiceIniReaderManager: owner of the readers of data\Juice.ini, the build label and data\Changes.txt.

#ifndef JUICE_JUICEINIREADERMANAGER_H
#define JUICE_JUICEINIREADERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inireader.h"

namespace Juice {

/// Holds the three Juice ini readers (Juice.ini settings, build label, change list) and hands them out.
class JuiceIniReaderManager
{
    IniReaderJuiceIni theJuiceIniInstance;
    IniReaderBuildLabel theBuildLabelInstance;
    IniReaderChanges theChangesInstance;

public:
    JuiceIniReaderManager();

    virtual ~JuiceIniReaderManager();

    // 0x82A954B8
    IniReaderJuiceIni *GetJuiceIniInstance()
    {
        return &theJuiceIniInstance;
    }

    IniReaderBuildLabel *GetBuildLabelInstance();

    // 0x82A954C8
    IniReaderChanges *GetChangesInstance()
    {
        return &theChangesInstance;
    }
};

} // namespace Juice

#endif // JUICE_JUICEINIREADERMANAGER_H
