// (c) Electronic Arts. All Rights Reserved.
/// \file
/// An input: a pad read through an input map.

#ifndef SCAFFOLD_CORE_INPUT_INPUT_H
#define SCAFFOLD_CORE_INPUT_INPUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inputmap.h"
#include "inputpad.h"

class cInputPad;

/// A pad paired with an input map: GetValue and GetState evaluate the map's named states (with
/// optional arguments) on the pad.
class cInput
{
    cInputPad *mPad;
    cInputMap *mMap;

public:
    // 0x82A7F3A8
    cInput(cInputPad *pad, cInputMap *map)
        : mPad(pad)
        , mMap(map)
    {
    }

    // 0x82A7BB60
    virtual ~cInput()
    {
    }

    // 0x82A7BB78
    void SetPad(cInputPad *pad)
    {
        mPad = pad;
    }

    // 0x82A7BB88
    void SetMap(cInputMap *map)
    {
        mMap = map;
    }

    /// Whether there is a pad and it is connected (it reported buttons).
    // 0x827F4420
    bool IsActive() const
    {
        return mPad != NULL && mPad->GetNumButtons() != 0;
    }

    float GetValue(int, eButtonModifiers, float, float, float, float, float, float, float, float) const;

    // 0x827F4458
    float GetValue(int state, float garg0, float garg1, float garg2, float garg3) const
    {
        return mMap->GetValue(mPad, state, garg0, garg1, garg2, garg3);
    }

    float GetValue(int) const;

    bool GetState(int, eButtonModifiers, float, float, float, float, float, float, float, float) const;

    // 0x82966220
    bool GetState(int state, float garg0, float garg1, float garg2, float garg3) const
    {
        return mMap->GetState(mPad, state, garg0, garg1, garg2, garg3);
    }

    // 0x838302D8
    bool GetState(int state) const
    {
        return mMap->GetState(mPad, state);
    }

    // 0x82A81248
    cInputPad *GetPad()
    {
        return mPad;
    }

    // 0x82A7BB98
    cInputMap *GetMap()
    {
        return mMap;
    }
};

#endif // SCAFFOLD_CORE_INPUT_INPUT_H
