// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptMovie: the frame list of a sprite (a movie clip) or of a whole animation.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, AptMovie 12 bytes, same members) and the Apt 3.02.02 AptMovie.h. Its location in
/// this version is UNPROVEN (no file list names it; Apt 3.02.02 keeps it in source/Apt).

#ifndef APT_APTMOVIE_H
#define APT_APTMOVIE_H

#if defined _MSC_VER
    #pragma once
#endif

#define APTMOVIE_MAXDUPLICATES  256
#define APTMOVIE_LABELHASHSIZE  2

struct AptFrame;
struct AptConstFile;
struct AptDisplayList;
class AptPseudoDisplayList;

class AptNativeHash;
class AptCIH;
class EAStringC;

/// A movie: a "sprite" in swf terminology (a Movie Clip in the Flash GUI). The frames and the
/// label hash live in the loaded movie data; resolve() turns their file offsets into pointers.
struct AptMovie
{
    int nFrames;
    AptFrame *aFrames;
    AptNativeHash *phLabels;

public:
    void resolve(unsigned char *pBase, AptConstFile *aConstantFile, int *pnCurrentConstantIndex);
    void unresolve(unsigned char *pBase, int *pnCurrentConstantIndex);
    void DoTemporaryFrameControls(AptPseudoDisplayList *pPseudoDisplayList, int nFrame) const;
    void doFrameControls(AptDisplayList *pDisplayList, AptCIH *pSprInst, int nFrame) const;
    void queueFrameActions(AptCIH *pInst, int nFrame) const;
    void runFrameActions(AptCIH *pInst, int nFrame) const;
    int labelToFrame(const EAStringC *pLabel) const;   // the frame with that label, -1 if none
};

#endif // APT_APTMOVIE_H
