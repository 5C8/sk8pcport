// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSMixMaster: owner of the Nicotine mixer's main mix map.
/// The library shipped without debug info, so this header was rebuilt from the binary (layout from the
/// code, names from the Skate 2 PDB, Nicotine 1.02.00, which has the same class).

#ifndef NICOTINE_NFSMIXMASTER_HPP
#define NICOTINE_NFSMIXMASTER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "mixermembase.hpp"

class NFSMixMap;

namespace Nicotine {
class IDynamicMixer;
}

/// The mixer's master: makes the main mix map from the game's map data, creates its states and runs it
/// every frame once it is ready. One instance (pInstance), made by IDynamicMixer::CreateInstance.
class NFSMixMaster : public MixerMemBase
{
public:
    static NFSMixMaster *pInstance;

    NFSMixMap *m_pMainMixMap;

private:
    int *m_pMainMixMapData;
    int mNumStates;
    int m_StateRefCount[25];
    bool m_bMapReady;
    int *m_pSBActiveMasks;
    int m_LoadMapID;
    NFSMixMaster *m_pMixMaster;

public:
    NFSMixMaster();

    ~NFSMixMaster();

    // 0x831C2538
    static NFSMixMaster *Get()
    {
        return pInstance;
    }

    void CreateMainMainMap(int *pData, int *pSBActiveMasks);

    void DestroyMainMainMap();

    void AssignSFXCallbacks(Nicotine::IDynamicMixer *pMixerInterface);

    void AssignMixMap(int *pData);

    void ProcessMixMap(float dt, int ecam);

    void InitMixMap();

    // 0x831C0178
    void SetNumStates(int numStates)
    {
        mNumStates = numStates;
    }

    // 0x831C35B0
    int GetNumStates()
    {
        return mNumStates;
    }

private:
    void TestSETAllocationParams();
};

#endif // NICOTINE_NFSMIXMASTER_HPP
