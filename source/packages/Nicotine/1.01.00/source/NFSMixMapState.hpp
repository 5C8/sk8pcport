// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSMixMapState: one state (one copy per sound object) of a Nicotine mix map.
/// The library shipped without debug info, so this header was rebuilt from the binary (layout from the
/// code, names from the Skate 2 PDB, Nicotine 1.02.00, which has the same class).

#ifndef NICOTINE_NFSMIXMAPSTATE_HPP
#define NICOTINE_NFSMIXMAPSTATE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "nicotine/NFSMixerDefines.hpp"
#include "mixermembase.hpp"

class NFSMixMap;

/// One state of a mix map: the state's section headers in the map data, the procedure tables of its mix
/// controls, channels and events, and how many of each it added. The copies of a state are chained from
/// the first instance (m_pFirstInstance).
class NFSMixMapState : public MixerMemBase
{
public:
    NFSMixMap *m_pNFSMixMap;
    stMixStateParams m_MixStateParams;
    stMixMapStateHdr *m_pMMStateHdr;
    stMixCtlHdr *m_pMixCtlHdr;
    st3DMixCtlHdr *m_p3DMixCtlHdr;
    stMixEventHdr *m_pEvtMixCtlHdr;
    stMixChHdr *m_pMixChHdr;
    stMixChHdr *m_pSubChHdr;
    int *m_pChOutArrays;
    int m_StateIndex;
    int m_ThisStateRefCnt;
    int m_ObjectIndex;
    int m_NumStateCopies;
    int m_MixCtlsAdded;
    int m_3DMixCtlsAdded;
    int m_EvtMixCtlsAdded;
    int m_SubMixChannelsAdded;
    int m_MasterChannelsAdded;
    NFSMixMapState *m_pFirstInstance;

    NFSMixMapState();

    virtual ~NFSMixMapState();

    virtual void Initialize(NFSMixMap *pmm, int stateindex, int numstatecopies, int objnum);

    void AddMixState(int objnum, NFSMixMapState *pinst0);

    void RemoveState();

    void DestroyState();

    NFSMixMap *GetConnectMap(int);

    NFSMixMapState *GetMixMapProc(int refcnt);

    stMixCtlProc *GetMixCtlProc(int nMIXCTLIN_ID, int nInstance);

    st3DMixCtlProc *Get3DMixCtlProc(int n3DMIXCTLCREATE_ID, int nInstance);

    stEvtMixCtlProc *GetEvtMixCtlProc(int nEVENTID, int nInstance);

    stSubMixChProc *GetSubMixChProc(int nMIXCHIN_ID, int nInstance);

    stMasterMixChProc *GetMasterMixChProc(int nMIXCHIN_ID, int nInstance);

    NFSMixMapState *GetMixMapProcAddress();

    void InitializeSubChannels();

    void InitializeMasterChannels();

    // 0x831C2528
    int GetNumStateCopies()
    {
        return m_NumStateCopies;
    }

    // 0x831C8820
    int GetNumMixCtlsAdded()
    {
        return m_MixCtlsAdded;
    }

    // 0x831C8828
    int GetNumEvtMixCtlsAdded()
    {
        return m_EvtMixCtlsAdded;
    }

    // 0x831C8830
    int GetNum3DMixCtlsAdded()
    {
        return m_3DMixCtlsAdded;
    }

    // 0x831C8838
    int GetNumSubMixChannelsAdded()
    {
        return m_SubMixChannelsAdded;
    }

    // 0x831C2530
    int GetNumMasterChannelsAdded()
    {
        return m_MasterChannelsAdded;
    }

    // 0x831C35B8
    void SetStateHdr(stMixMapStateHdr *pStateHdr)
    {
        m_pMMStateHdr = pStateHdr;
    }

    void SetFirstStateInst(NFSMixMapState *pFirstInstance);

    int GetStateRefCount();

    void CreateMixCtls();

    void Create3DMixCtls();

    void CreateEvtMixCtls();

    void CreateSubMixChannels();

    void CreateMasterMixChannels();

    void ProcessMixMap(float dt);

    void UpdateState(float dt);
};

#endif // NICOTINE_NFSMIXMAPSTATE_HPP
