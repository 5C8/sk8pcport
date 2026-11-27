// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::Pin, the living world wrapper of a RAIN road network pin (pegasus::tRAINPin).

#ifndef LIVINGWORLD_RAIN_PIN_H
#define LIVINGWORLD_RAIN_PIN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/raindata.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// A connection point of a road network item (wraps a pegasus::tRAINPin): the item and item pin it connects to, its
/// lanes and the passages available from each lane.
class Pin
{
    pegasus::tRAINPin *mpPegasusPin;
    bool mValid;

public:
    Pin(pegasus::tRAINPin *pPegasusPin);

    virtual ~Pin();

    void Init();

    void Deinit();

    void Update(float dT);

    // 0x82AC85E0
    unsigned __int64 GetItemID() const
    {
        return mpPegasusPin->m_ItemID;
    }

    // 0x82AC85F0
    pegasus::eRAINItemType GetItemType() const
    {
        return mpPegasusPin->m_ItemType;
    }

    // 0x82AC8600
    unsigned int GetItemPinIndex() const
    {
        return mpPegasusPin->m_ItemPinIndex;
    }

    // 0x82B5A4A0
    unsigned int GetNumLanes() const
    {
        return mpPegasusPin->m_uiNumLanes;
    }

    // 0x82B5A4B0
    unsigned int GetNumLanePassages(int lane) const
    {
        return mpPegasusPin->m_iNumAvailablePassages[lane];
    }

    // 0x82B5A4D0
    int GetLanePassage(int lane, int passageIndex) const
    {
        return mpPegasusPin->m_AvailablePassages[lane][passageIndex];
    }

    // 0x82B5A4F8
    bool IsValid() const
    {
        return mValid && mpPegasusPin != NULL;
    }

    // 0x82AC8610
    void SetValid(bool valid)
    {
        mValid = valid;
    }
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_PIN_H
