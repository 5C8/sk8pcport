// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cInputMap: input maps compiled from the map file, evaluated per pad.

#ifndef SCAFFOLD_CORE_INPUT_INPUTMAP_H
#define SCAFFOLD_CORE_INPUT_INPUTMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"

class cInputMapParser;
class cInputPad;

// Compiled input program word (4 bytes: base, unary, binary, branch, load and float forms); its
// definition has no header yet.
union tInputOpCode;

/// scaffold types (scaffold.lib).
enum eButtonModifiers
{
    kButtonModifierValue = 0,
    kButtonModifierHeld = 1,
    kButtonModifierPressed = 2,
    kButtonModifierReleased = 3,
    kButtonModifierRepeat = 4,
    kButtonModifierDefault = 5,
    kButtonModifierNum = 6,
};

/// Input map: LoadMapFile reads a map file, CompileMap compiles the expression of a map id to a program of
/// opcodes (tInputOpCode) with cInputMapParser, and GetValue and GetState run that program against a pad
/// (optionally with a button modifier and the gesture and chord values g0..g3 / c0..c3).
class cInputMap
{
    int mMaxMaps;
    int *mMapOffset;
    cInputMapParser *mParser;
    int mOpCodeLen;
    int mOpCodeTop;
    tInputOpCode *mOpCodeBuf;

public:
    void Init(int maxMaps);

    void Purge();

    void LoadMapFile(const char *mem, unsigned __int64 len);

    void LoadMapFile(const char *fn);

    void CompileMap(int id, const char *ident);

    void PurgeMapFile();

    float GetValue(cInputPad *pad, int id, eButtonModifiers modifier, float g0, float g1, float g2, float g3, float c0, float c1, float c2, float c3) const;

    float GetValue(cInputPad *pad, int id, float g0, float g1, float g2, float g3) const;

    float GetValue(cInputPad *pad, int id) const;

    bool GetState(cInputPad *pad, int id, eButtonModifiers modifier, float g0, float g1, float g2, float g3, float c0, float c1, float c2, float c3) const;

    bool GetState(cInputPad *pad, int id, float g0, float g1, float g2, float g3) const;

    bool GetState(cInputPad *pad, int id) const;
};

extern const xcore::MemCategoryID kMemCategory_System;

#endif // SCAFFOLD_CORE_INPUT_INPUTMAP_H
