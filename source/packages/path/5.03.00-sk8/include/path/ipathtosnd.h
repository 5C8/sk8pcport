// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path::IPathToSnd: Path's interface to the sound library, which creates the tracks Path plays.

#ifndef PATH_IPATHTOSND_H
#define PATH_IPATHTOSND_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Path {

class IPathTrack;

/// The sound implementation Path plays through: creates stream and bank tracks (IPathTrack) and
/// gives the default play options. sndimp is the instance in use (PathToRWAudioCore).
class IPathToSnd
{
public:
    static IPathToSnd *sndimp;

    IPathToSnd()
    {
    }

    virtual ~IPathToSnd()
    {
    }

    virtual int CreateStreamTrack(IPathTrack **, int, float, int) = 0;

    virtual int CreateBankTrack(IPathTrack **, int) = 0;

    virtual void GetDefaultPlayOpts(void *) = 0;
};

} // namespace Path

#endif // PATH_IPATHTOSND_H
