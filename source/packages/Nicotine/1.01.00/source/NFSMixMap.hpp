// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSMixMap: the Nicotine mixer's mix map, the network of mix controls, sub and master mix channels,
/// 3D mix controls and event mix controls that turns the game's mix inputs into each sound object's outputs.
/// The library shipped without debug info, so this header was rebuilt from the binary (layout from the
/// code, names from the Skate 2 PDB, Nicotine 1.02.00, which has the same class).

#ifndef NICOTINE_NFSMIXMAP_HPP
#define NICOTINE_NFSMIXMAP_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "nicotine/NFSMixerDefines.hpp"
#include "mixermembase.hpp"

class NFSMixMapState;
class NFSMixMaster;

namespace Nicotine {
class DMixIO;
class IDynamicMixer;
}

/// A mix map: the map data the game loads (states, each with its mix objects), the memory blocks of every
/// object's shared and per-copy data, the DMixIO objects the sound objects connect to, and the per-frame
/// update of controls, channels and events. The main map's states are copied once per sound object that
/// uses them (m_StateRefCount).
class NFSMixMap : public MixerMemBase
{
public:
    int mNumStates;
    int m_StateRefCount[25];
    Nicotine::IDynamicMixer *mpMixerInterface;
    NFSMixMaster *m_pNFSMixMaster;
    stMixMapHeader *m_pMMHdr;
    int m_MapType;
    int m_PrevCamState;
    int m_CurCamState;
    float m_fDeltaTime;
    float m_msDeltaTime;
    NFSMixMap *m_pMasterMixMap;
    int *m_pMixMap;
    int m_dummyout;
    NFSMixMapState **m_pStateProcs;
    NFSMixMapState **m_pStateProcMemBlock;
    Nicotine::DMixIO **m_pDMixIOObj;
    Nicotine::DMixIO **m_pDMixIOMemBlock;
    int m_nStateMapCount;
    int m_nTotalDMixIO;
    int m_nTotalDMix3DIO;
    int m_nAssignedDMixIOBlocks;
    int m_nAssignedDMix3DIOBlocks;
    int m_nAssignedInputBlocks;
    int m_nAssignedMixMapStates;
    int m_SharedMixCtlCount;
    int m_SharedMixCtlsAssigned;
    int m_UniqueMixCtlsAssigned;
    int m_CurveProcsAdded;
    int m_ScaleParamsAdded;
    int m_ScaleParamsIDCount;
    int m_CurveProcsTotal[10][2];
    int m_SharedSubMixCount;
    int m_SharedMasterMixCount;
    int m_Shared3DMixCtlCount;
    int m_SharedEvtMixCtlCount;
    int m_nAssignedMixCtlProc;
    int m_AssignedMixCtlsShared;
    int m_AssignedMixCtlsUnique;
    int m_nAssignedSubMixProc;
    int m_nAssignedSubMixShared;
    int m_nAssignedSubMixUnique;
    int m_nAssignedMasterMixProc;
    int m_nAssignedMasterMixShared;
    int m_nAssignedMasterMixUnique;
    int m_nAssigned3DMixCtlProc;
    int m_nAssigned3DMixCtlShared;
    int m_nAssigned3DMixCtlUnique;
    int m_nAssignedEvtMixCtlProc;
    int m_nAssignedEvtMixCtlShared;
    int m_nAssignedEvtMixCtlUnique;
    int *m_pMasterChannelOutputArrayBlock;
    int **m_pDynMixInputBlocks;
    int **m_pScalePtrArray;
    stCurveDataProc *m_pCurveDataArray;
    stMixCtlSharedData *m_pMixCtlData_S;
    stMixCtlUniqueData *m_pMixCtlData_U;
    stMixCtlProc *m_pMixCtlProc;
    stEvtMixCtlProc *m_pEvtMixCtlProc;
    stEvtMixCtlSharedData *m_pEvtMixCtlData_S;
    stEvtMixCtlUniqueData *m_pEvtMixCtlData_U;
    st3DMixCtlProc *m_p3DMixCtlProc;
    st3DMixCtlSharedData *m_p3DMixCtlData_S;
    st3DMixCtlUniqueData *m_p3DMixCtlData_U;
    stMixChSharedData *m_pSubChData_S;
    stMixChUniqueData *m_pSubChData_U;
    stSubMixChProc *m_pSubChProc;
    stMasterMixChSharedData *m_pMasterChData_S;
    stMasterMixChUniqueData *m_pMasterChData_U;
    stMasterMixChProc *m_pMasterChProc;
    int m_SFXOBJsAdded;
    int m_SFXCTLsAdded;
    int m_DataProcsAdded;
    int m_MixCtlsAdded;
    int m_3DMixCtlsAdded;
    int m_SubMixChannelsAdded;
    int m_MasterChannelsAdded;
    int m_EventCtlsAdded;
    int m_n3DCamStatesAdded;
    int m_nTotalMasterChannelInputs;
    int m_nTotalMasterChannel3DOutputs;
    int m_nTotalSubChannelInputs;
    int m_nTotalSubChannel3DOutputs;
    int m_nTotalUniqueMasterChannels;
    int m_CurrentMasterInputOffset;
    int m_CurrentSubInputOffset;
    int *m_pMasterChannelInputs;
    int *m_pSubChannelInputs;
    int m_CurrentStateProcBlockOffset;
    int m_CurrentEvtMixCtlPtrBlockOffset;
    int m_Current3DMixCtlPtrBlockOffset;
    int m_CurrentSubChannelPtrBlockOffset;
    int m_CurrentMasterChannelPtrBlockOffset;
    int m_CurrentMasterInputBlockOffset;
    int m_CurrentSubInputBlockOffset;
    int m_CurrentMasterOutputBlockOffset;
    float m_fDeltaTimeRatio[2];

    NFSMixMap();

    virtual ~NFSMixMap();

    void Init(NFSMixMaster *pmaster);

    void DestroyMainMixMap();

    void ResetMapData();

    void SetupStateRefCount();

    void AllocateMixerMemory();

    void PreProcessMixMap();

    void AllocateInputArrays();

    void AllocateDMixIOArrays();

    NFSMixMapState *GetNextMapState(bool bincrement);

    stCurveDataProc *GetCurveDataPtr(stMixCtlParams *pparams);

    int *AddScaleIDs(stMixEvtParams *pevtmixctl, int instance);

    int *AddScaleIDs(stMixCtlParams *pmixctl, int instance);

    stMixCtlProc *GetProcessMixCtlPtr(bool bincrement);

    void AssignMixCtlDataPtrs(stMixCtlProc *pmixctl, stMixCtlParams *pparms, int nstateindex, int ctlcount);

    stSubMixChProc *GetNextSubMixProc(bool bincrement);

    stMixChSharedData *GetNextSubMixShared(bool bincrement);

    stMixChUniqueData *GetNextSubMixUnique(bool bincrement);

    stMasterMixChProc *GetNextMasterMixProc(bool bincrement);

    stMasterMixChSharedData *GetNextMasterMixShared(bool bincrement);

    stMasterMixChUniqueData *GetNextMasterMixUnique(bool bincrement);

    st3DMixCtlProc *GetNext3DMixCtlProc(bool bincrement);

    st3DMixCtlSharedData *GetNext3DMixCtlShared(bool bincrement);

    st3DMixCtlUniqueData *GetNext3DMixCtlUnique(bool bincrement);

    stEvtMixCtlProc *GetNextEvtMixCtlProc(bool bincrement);

    stEvtMixCtlSharedData *GetNextEvtMixCtlShared(bool bincrement);

    stEvtMixCtlUniqueData *GetNextEvtMixCtlUnique(bool bincrement);

    NFSMixMap *GetMasterMixMap();

    NFSMixMap *GetSecondaryMap();

    // 0x831C35C0
    int GetMapType()
    {
        return m_MapType;
    }

    virtual void InitMixMap(int *pmixmap, NFSMixMap *pMasterMixMap);

    void CreateMainMapState(int estate, int numstates, int objnum);

    void InitMainMapStates();

    void AddMapState(int, int);

    virtual void ProcessMixMap(float dt, int camstate);

    void Update3DMixCtls();

    void UpdateEvtMixCtls();

    void UpdateADSREvent(stEvtMixCtlProc *pProc);

    void UpdateASREvent(stEvtMixCtlProc *pProc);

    void UpdateAREvent(stEvtMixCtlProc *pProc);

    void UpdateLFOEvent(stEvtMixCtlProc *pProc);

    void UpdateSubChannels();

    void UpdateMasterChannels();

    void MixMasterChannels();

    void SetupStateRefCountFromGame(int, int);

    void SetupStateProcArrays();

    int *GetMasterChannelInputPtr(int nsize);

    int *GetSubChannelInputPtr(int nsize);

    int *GetMasterChannelOutputArrayPtr(int nNumChannels);

    int *GetNextInputBlock(bool bincrement);

    int GetMapStateCopies(int nstate);

    void ConnectMixMap();

    int *GetObjectPtr(int sfxid, bool busedB, bool bHACKINIT);

    stMasterMixChProc *GetMasterMixChProc(int liSfxid);

    void AssignSFXCallbacks(Nicotine::IDynamicMixer *pMixerInterface);

    bool SETSFXID(int id, int *ptr);

    void TestSETAllocationParams();
};

#endif // NICOTINE_NFSMIXMAP_HPP
