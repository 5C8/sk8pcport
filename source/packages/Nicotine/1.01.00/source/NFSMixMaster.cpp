// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSMixMaster: makes, initializes, runs and destroys the mixer's main mix map.
/// The library shipped without debug info, so this file was rebuilt from the binary (names of locals are
/// reconstructions or the Skate 2 PDB's; the definition order follows the Skate 2 PDB's lines, Nicotine 1.02.00).

#include "NFSMixMaster.hpp"
#include "NFSMixMap.hpp"
#include "NFSMixMapState.hpp"
#include "nicotine/NFSMixerDefines.hpp"
#include "mixermembase.hpp"

rw::IResourceAllocator *MixerMemBase::pAllocator;
NFSMixMaster *NFSMixMaster::pInstance;

// 0x831C1298
NFSMixMaster::NFSMixMaster()
{
    pInstance = this;

    for (int i = 0; i < (int)(sizeof(m_StateRefCount) / sizeof(m_StateRefCount[0])); ++i)
    {
        m_StateRefCount[i] = 0;
    }

    m_pMainMixMapData = NULL;
    m_pMainMixMap = NULL;
    mNumStates = 0;
    m_bMapReady = false;
    m_pMixMaster = NULL;
}

// 0x831C12D8
NFSMixMaster::~NFSMixMaster()
{
    pInstance = NULL;

    if (m_pMainMixMap)
    {
        delete m_pMainMixMap;
        m_pMainMixMap = NULL;
    }
}

/**
  \brief Sets the map data InitMixMap builds the main map from.
*/
// 0x831C13B8
void NFSMixMaster::AssignMixMap(int *pData)
{
    m_pMainMixMapData = pData;
}

// 0x831C13C0
void NFSMixMaster::TestSETAllocationParams()
{
    m_pMainMixMap->TestSETAllocationParams();
}

// 0x831C1338
void NFSMixMaster::DestroyMainMainMap()
{
    if (m_pMainMixMap)
    {
        m_pMainMixMap->DestroyMainMixMap();
        delete m_pMainMixMap;
        m_pMainMixMap = NULL;
    }

    m_bMapReady = false;

    if (m_pMainMixMapData)
    {
        m_pMainMixMapData = NULL;
    }
}

/**
  \brief Makes the main mix map (not yet initialized: InitMixMap does that).
  \param pData           The game's map data.
  \param pSBActiveMasks  Active masks of the map's sound banks.
*/
// 0x831C1558
void NFSMixMaster::CreateMainMainMap(int *pData, int *pSBActiveMasks)
{
    m_pMixMaster = this;
    m_bMapReady = false;

    m_pMainMixMap = new ("NFSMixMap") NFSMixMap;
    m_pMainMixMap->Init(this);

    m_pSBActiveMasks = pSBActiveMasks;
    m_pMainMixMapData = pData;
}

/**
  \brief Builds the main map: reads its states, allocates the mixer's memory, creates every copy of every
         state, then their sub and master mix channels, and marks the map ready.
*/
// 0x831C13C8
void NFSMixMaster::InitMixMap()
{
    m_pMainMixMap->InitMixMap(m_pMainMixMapData, m_pMainMixMap);
    m_pMainMixMap->AllocateMixerMemory();

    for (int state = 0; state < mNumStates; ++state)
    {
        m_StateRefCount[state] = m_pMainMixMap->GetMapStateCopies(state);
    }

    for (int state = 0; state < mNumStates; ++state)
    {
        for (int copy = 0; copy < m_StateRefCount[state]; ++copy)
        {
            m_pMainMixMap->CreateMainMapState(state, m_StateRefCount[state], copy);
        }
    }

    m_pMainMixMap->AllocateInputArrays();

    for (int state = 0; state < mNumStates; ++state)
    {
        for (int copy = 0; copy < m_pMainMixMap->m_StateRefCount[state]; ++copy)
        {
            NFSMixMapState *pMixMapState = m_pMainMixMap->m_pStateProcs[state]->GetMixMapProc(copy);

            pMixMapState->CreateSubMixChannels();
            pMixMapState->CreateMasterMixChannels();
        }
    }

    m_pMainMixMap->InitMainMapStates();
    m_bMapReady = true;
}

// 0x831C1528
void NFSMixMaster::AssignSFXCallbacks(Nicotine::IDynamicMixer *pMixerInterface)
{
    m_pMainMixMap->AssignSFXCallbacks(pMixerInterface);
}

/**
  \brief Runs the main map for a frame once it is ready.
  \param dt    Frame time.
  \param ecam  Camera state.
*/
// 0x831C1530
void NFSMixMaster::ProcessMixMap(float dt, int ecam)
{
    if (m_bMapReady)
    {
        m_pMainMixMap->ProcessMixMap(dt, ecam);
    }
}
