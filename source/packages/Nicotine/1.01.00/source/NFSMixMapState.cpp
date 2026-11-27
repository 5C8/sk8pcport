// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSMixMapState: one state of a Nicotine mix map, one copy per sound object using it. Creates the state's
/// mix controls, 3D mix controls, event mix controls and sub and master mix channels from the map data, and
/// fills their input lists.
/// The library shipped without debug info, so this file was rebuilt from the binary (names of locals are
/// reconstructions or the Skate 2 PDB's; the definition order follows the Skate 2 PDB's lines, Nicotine 1.02.00).

#include "NFSMixMapState.hpp"
#include "NFSMixMap.hpp"
#include "nicotine/NFSMixerDefines.hpp"
#include "nicotine/nfsmixshape.hpp"
#include "mixermembase.hpp"

/// The copy (object index) of a state an ID refers to: bits 11-15 of mix control, input and output IDs.
enum
{
    kObjIndexShift = 11,
    kObjIndexMask = 0x1F << kObjIndexShift
};

/// Full scale of a Q15 level.
enum { kQ15FullScale = 0x7FFF };

/// Output of a master channel before its first update (hundredths of dB: -100 dB, silence).
enum { kSilentOutput = -10000 };

/// Outputs (ints) each sound object has in a state's channel output array.
enum { kOutputsPerSfxObj = 16 };

/// Output value of an unconnected 3D input (-100 dB; unused).
int nDUMMY_3DOUT = -10000;

// 0x831C8840
NFSMixMapState::NFSMixMapState()
{
}

/**
  \brief Sets up one copy of the state. The first copy (objnum 0) starts the state's reference count; every
         later one adds to it and passes the new count to the copies before it.
  \param pmm             The map.
  \param stateindex      The state's index in the map.
  \param numstatecopies  Number of copies the map makes of the state.
  \param objnum          This copy's object index.
*/
// 0x831C8850
void NFSMixMapState::Initialize(NFSMixMap *pmm, int stateindex, int numstatecopies, int objnum)
{
    m_pNFSMixMap = pmm;
    m_StateIndex = stateindex;
    m_NumStateCopies = numstatecopies;
    m_ObjectIndex = objnum;

    if (objnum == 0)
    {
        m_ThisStateRefCnt = 1;
    }
    else
    {
        m_pFirstInstance->m_ThisStateRefCnt++;

        // The copies are consecutive, starting with the first n.
        for (int n = 0; n < objnum; ++n)
        {
            m_pFirstInstance[n].m_ThisStateRefCnt = m_pFirstInstance->m_ThisStateRefCnt;
        }
    }
}

/**
  \brief The number of copies of the state made so far.
*/
// 0x831C88B8
int NFSMixMapState::GetStateRefCount()
{
    return m_pFirstInstance->m_ThisStateRefCnt;
}

/**
  \brief Forgets the state's objects (their memory belongs to the map).
*/
// 0x831C88C8
void NFSMixMapState::DestroyState()
{
    m_NumStateCopies = 0;
    m_MixCtlsAdded = 0;
    m_EvtMixCtlsAdded = 0;
    m_3DMixCtlsAdded = 0;
    m_SubMixChannelsAdded = 0;
    m_MasterChannelsAdded = 0;
    m_pFirstInstance = NULL;

    if (m_pChOutArrays)
    {
        m_pChOutArrays = NULL;
    }
}

// 0x831C8900
NFSMixMapState::~NFSMixMapState()
{
}

/**
  \brief A mix control of one copy of the state.
  \param nMIXCTLIN_ID  The control's ID (its index in the low byte).
  \param nInstance     The copy.
  \return              The control's procedure, or NULL when the copy has no such control.
*/
// 0x831C8910
stMixCtlProc *NFSMixMapState::GetMixCtlProc(int nMIXCTLIN_ID, int nInstance)
{
    NFSMixMapState *pstate = m_pFirstInstance + nInstance;
    const int idx = nMIXCTLIN_ID & MIXCTLIN_INDEX_MASK;

    if (pstate && idx < pstate->GetNumMixCtlsAdded())
    {
        return &pstate->m_MixStateParams.pMixCtlProcs[idx];
    }

    return NULL;
}

/**
  \brief A 3D mix control of one copy of the state.
  \param n3DMIXCTLCREATE_ID  The control's ID (its index in the low byte).
  \param nInstance           The copy.
  \return                    The control's procedure, or NULL when the copy has no such control.
*/
// 0x831C8958
st3DMixCtlProc *NFSMixMapState::Get3DMixCtlProc(int n3DMIXCTLCREATE_ID, int nInstance)
{
    NFSMixMapState *pstate = m_pFirstInstance + nInstance;
    const int idx = n3DMIXCTLCREATE_ID & 0xFF;

    if (pstate && idx < pstate->GetNum3DMixCtlsAdded())
    {
        return &pstate->m_MixStateParams.p3DMixCtlProc[idx];
    }

    return NULL;
}

/**
  \brief An event mix control of one copy of the state.
  \param nEVENTID   The control's ID (its index in the low byte).
  \param nInstance  The copy.
  \return           The control's procedure, or NULL when the copy has no such control.
*/
// 0x831C89A0
stEvtMixCtlProc *NFSMixMapState::GetEvtMixCtlProc(int nEVENTID, int nInstance)
{
    NFSMixMapState *pstate = m_pFirstInstance + nInstance;
    const int idx = nEVENTID & 0xFF;

    if (pstate && idx < pstate->GetNumEvtMixCtlsAdded())
    {
        return &pstate->m_MixStateParams.pEvtMixCtlProc[idx];
    }

    return NULL;
}

/**
  \brief A sub mix channel of one copy of the state.
  \param nMIXCHIN_ID  The channel's ID (its index in the low byte).
  \param nInstance    The copy.
  \return             The channel's procedure, or NULL when the copy has no such channel.
*/
// 0x831C89E8
stSubMixChProc *NFSMixMapState::GetSubMixChProc(int nMIXCHIN_ID, int nInstance)
{
    NFSMixMapState *pstate = m_pFirstInstance + nInstance;
    const int idx = nMIXCHIN_ID & MIXCHIN_INDEX_MASK;

    if (pstate && idx < pstate->GetNumSubMixChannelsAdded())
    {
        return &pstate->m_MixStateParams.pSubMixChProcs[idx];
    }

    return NULL;
}

/**
  \brief A master mix channel of one copy of the state.
  \param nMIXCHIN_ID  The channel's ID (its index in the low byte).
  \param nInstance    The copy.
  \return             The channel's procedure, or NULL when the copy has no such channel.
*/
// 0x831C8A30
stMasterMixChProc *NFSMixMapState::GetMasterMixChProc(int nMIXCHIN_ID, int nInstance)
{
    NFSMixMapState *pstate = m_pFirstInstance + nInstance;
    const int idx = nMIXCHIN_ID & MIXCHIN_INDEX_MASK;

    if (pstate && idx < pstate->GetNumMasterChannelsAdded())
    {
        return &pstate->m_MixStateParams.pMasterMixChProcs[idx];
    }

    return NULL;
}

/**
  \brief Creates the state's mix controls from the map data: for each, its curve processor, its scale
         inputs, and its shared data (object ID, map parameters, offset and ratio of its swing).
*/
// 0x831C8A78
void NFSMixMapState::CreateMixCtls()
{
    stMixMapStateHdr *lpStateHdr = m_pMMStateHdr;
    const int liOffset = lpStateHdr->OffsetMixCtlData;

    m_MixCtlsAdded = 0;

    if (liOffset < 0)
    {
        return;
    }

    m_pMixCtlHdr = (stMixCtlHdr *)((char *)lpStateHdr + liOffset);

    if (m_pMixCtlHdr->NumMixCtls <= 0)
    {
        return;
    }

    stMixCtlParams *pparams = (stMixCtlParams *)(m_pMixCtlHdr + 1);
    m_MixStateParams.pMixCtlProcs = m_pNFSMixMap->GetProcessMixCtlPtr(false);

    for (int liCtl = 0; liCtl < m_pMixCtlHdr->NumMixCtls; ++liCtl)
    {
        // The curve processor is looked up with this copy's object index in the input ID.
        stMixCtlParams mixctlparm = *pparams;
        mixctlparm.nINPUTID = (mixctlparm.nINPUTID & ~kObjIndexMask) | (m_ObjectIndex << kObjIndexShift);

        stCurveDataProc *pcurvedata = m_pNFSMixMap->GetCurveDataPtr(&mixctlparm);
        int *pscaleaddr = m_pNFSMixMap->AddScaleIDs(pparams, m_ObjectIndex);
        stMixCtlProc *pmcp = m_pNFSMixMap->GetProcessMixCtlPtr(true);
        m_pNFSMixMap->AssignMixCtlDataPtrs(pmcp, pparams, m_ObjectIndex, liCtl);

        // Object ID: the map type, the input's object type (top three bits, moved to bits 13-15), its state
        // and curve fields, and the control's index.
        pmcp->psdata->MIXCTLOBJID = (m_pNFSMixMap->m_MapType << 8) | ((pparams->nINPUTID >> 16) & 0xE000) |
                                      (pparams->nINPUTID & 0x0FFF0000) | liCtl;
        pmcp->psdata->pstMixCtlParms = pparams;
        pmcp->psdata->nOffset = 0;
        pmcp->psdata->nRatio = 0;

        // The swing: with bit 15 set a signed attenuation, otherwise the offset in hundredths of dB.
        if ((pparams->nUScaleCntSwing & 0x8000) == 0)
        {
            pmcp->psdata->nOffset = pparams->nUScaleCntSwing & 0x7FFF;
            pmcp->psdata->nRatio = kQ15FullScale - NFSMixShape::GetQ15FromHundredthsdB(-pmcp->psdata->nOffset);
        }
        else
        {
            pmcp->psdata->nRatio =
                kQ15FullScale - NFSMixShape::GetQ15FromHundredthsdB(pparams->nUScaleCntSwing | 0xFFFF0000);
        }

        pmcp->pudata->CmpdBOut = 0;
        pmcp->pudata->pstCurveData = pcurvedata;
        pmcp->pudata->ppScaleRatios = (int **)pscaleaddr;
        m_MixCtlsAdded++;

        // Next control: past its two words and its scale IDs (count in bits 16-20 of the second word).
        pparams = (stMixCtlParams *)((int *)pparams + ((mixctlparm.nUScaleCntSwing >> 16) & 0x1F) + 2);
    }
}

/**
  \brief Creates the state's sub mix channels. The first copy creates the shared data from the map data;
         later copies share the first copy's and get their own unique data.
*/
// 0x831C8C30
void NFSMixMapState::CreateSubMixChannels()
{
    stMixMapStateHdr *lpStateHdr = m_pMMStateHdr;
    const int liOffset = lpStateHdr->OffsetSubMixData;

    m_SubMixChannelsAdded = 0;

    if (liOffset < 0)
    {
        return;
    }

    stMixChHdr *lpChHdr = (stMixChHdr *)((char *)lpStateHdr + liOffset);
    m_SubMixChannelsAdded = 0;
    m_pSubChHdr = lpChHdr;

    if (lpChHdr->NumMixChannels <= 0)
    {
        return;
    }

    m_MixStateParams.pSubMixChProcs = m_pNFSMixMap->GetNextSubMixProc(false);

    stSubMixChParams *pSubMixParms = (stSubMixChParams *)(m_pSubChHdr + 1);

    for (int liChannel = 0; liChannel < m_pSubChHdr->NumMixChannels; ++liChannel)
    {
        stMixChSharedData *pSMSD;
        stSubMixChProc *pSMCP;
        stMixChUniqueData *pSMUD;

        if (m_ObjectIndex != 0)
        {
            pSMSD = m_pFirstInstance->m_MixStateParams.pSubMixChProcs[liChannel].pMixChData_S;
            pSMCP = m_pNFSMixMap->GetNextSubMixProc(true);
            pSMUD = m_pNFSMixMap->GetNextSubMixUnique(true);
        }
        else
        {
            pSMSD = m_pNFSMixMap->GetNextSubMixShared(true);
            pSMCP = m_pNFSMixMap->GetNextSubMixProc(true);
            pSMUD = m_pNFSMixMap->GetNextSubMixUnique(true);

            // Input ID: the channel's state (bits 8-15 of its ID, moved to 16-23), the mix channel type
            // and the channel's index.
            pSMSD->MIXCHINID = ((pSubMixParms->MIXCHID << 8) & 0xFF0000) | MIX_OBJ_TYPE_MIXCH |
                                  (pSubMixParms->MIXCHID & MIXCHID_MIXCH_TYPE_MASK) | liChannel;
            pSMSD->NumInputs = (pSubMixParms->MIXCHID & MIXCHID_NUM_INPUTS_MASK) >> 16;
            pSMSD->pMapParams = pSubMixParms;
        }

        pSMCP->pMixChData_S = pSMSD;
        pSMUD->Output = 0;
        pSMUD->pInputs = NULL;
        pSMCP->pMixChData_U = pSMUD;
        // Next channel: past its two words and its input IDs.
        pSubMixParms = (stSubMixChParams *)((int *)pSubMixParms + ((pSubMixParms->MIXCHID & MIXCHID_NUM_INPUTS_MASK) >> 16) + 2);
        m_SubMixChannelsAdded++;
    }
}

/**
  \brief Creates the state's master mix channels (as CreateSubMixChannels) and gives each the output block
         of its sound object in the state's channel output array (channels of one object are consecutive
         and share its block).
*/
// 0x831C8D78
void NFSMixMapState::CreateMasterMixChannels()
{
    stMixMapStateHdr *lpStateHdr = m_pMMStateHdr;
    const int liOffset = lpStateHdr->OffsetMasterMixData;

    m_MasterChannelsAdded = 0;

    if (liOffset < 0)
    {
        return;
    }

    stMixChHdr *lpChHdr = (stMixChHdr *)((char *)lpStateHdr + liOffset);
    m_pMixChHdr = lpChHdr;
    m_pChOutArrays = m_pNFSMixMap->GetMasterChannelOutputArrayPtr(lpChHdr->NumUniqueSFXOBJs);
    m_MasterChannelsAdded = 0;

    if (m_pMixChHdr->NumMixChannels <= 0)
    {
        return;
    }

    m_MixStateParams.pMasterMixChProcs = m_pNFSMixMap->GetNextMasterMixProc(false);

    int liPrevSfxObjId = 0;
    stMasterMixChParams *pMasterParms = (stMasterMixChParams *)(m_pMixChHdr + 1);
    int liOutputIndex = 0;

    for (int liChannel = 0; liChannel < m_pMixChHdr->NumMixChannels; ++liChannel)
    {
        stMasterMixChSharedData *pMMSD;
        stMasterMixChProc *pMMCP;
        stMasterMixChUniqueData *pMMUD;

        if (m_ObjectIndex != 0)
        {
            pMMSD = m_pFirstInstance->m_MixStateParams.pMasterMixChProcs[liChannel].pMixChData_S;
            pMMCP = m_pNFSMixMap->GetNextMasterMixProc(true);
            pMMUD = m_pNFSMixMap->GetNextMasterMixUnique(true);
        }
        else
        {
            pMMSD = m_pNFSMixMap->GetNextMasterMixShared(true);
            pMMCP = m_pNFSMixMap->GetNextMasterMixProc(true);
            pMMUD = m_pNFSMixMap->GetNextMasterMixUnique(true);

            pMMSD->pMapParams = pMasterParms;
            pMMSD->MIXCHINID = ((pMasterParms->MIXCHID << 8) & 0xFF0000) | MIX_OBJ_TYPE_MIXCH |
                                  (pMasterParms->MIXCHID & MIXCHID_MIXCH_TYPE_MASK) | liChannel;
            pMMSD->pPRESETS = NULL;
            pMMSD->NumInputs = (pMasterParms->MIXCHID & MIXCHID_NUM_INPUTS_MASK) >> 16;
        }

        pMMCP->pMixChData_S = pMMSD;
        pMMUD->Output = kSilentOutput;
        pMMUD->p3DData = NULL;
        pMMUD->pInputs = NULL;
        pMMUD->outputID = pMMSD->pMapParams->SFXOBJID | (m_ObjectIndex << kObjIndexShift);

        int *lpOutputs = &m_pChOutArrays[liOutputIndex];

        if (liPrevSfxObjId != pMMSD->pMapParams->SFXOBJID)
        {
            liOutputIndex += kOutputsPerSfxObj;
        }
        else
        {
            // Same object as the previous channel: its block.
            lpOutputs -= kOutputsPerSfxObj;
        }

        pMMUD->pOutputs = lpOutputs;
        pMMCP->pMixChData_U = pMMUD;
        liPrevSfxObjId = pMMSD->pMapParams->SFXOBJID;

        // Next channel: past its three words and its input IDs.
        pMasterParms = (stMasterMixChParams *)((int *)pMasterParms + ((pMasterParms->MIXCHID & MIXCHID_NUM_INPUTS_MASK) >> 16) + 3);
        m_MasterChannelsAdded++;
    }
}

/**
  \brief Creates the state's event mix controls: the first copy creates the shared data, every copy its
         envelope (cleared, with its trigger ID and scale inputs). Envelope times of zero are made 1.
*/
// 0x831C8F30
void NFSMixMapState::CreateEvtMixCtls()
{
    stMixMapStateHdr *lpStateHdr = m_pMMStateHdr;
    const int liOffset = lpStateHdr->OffsetEventCtlData;

    m_EvtMixCtlsAdded = 0;

    if (liOffset < 0)
    {
        return;
    }

    m_pEvtMixCtlHdr = (stMixEventHdr *)((char *)lpStateHdr + liOffset);

    if (m_pEvtMixCtlHdr->NumEvents <= 0)
    {
        return;
    }

    stMixEvtParams *pEvtMixParams = (stMixEvtParams *)(m_pEvtMixCtlHdr + 1);
    m_MixStateParams.pEvtMixCtlProc = m_pNFSMixMap->GetNextEvtMixCtlProc(false);

    for (int liCtl = 0; liCtl < m_pEvtMixCtlHdr->NumEvents; ++liCtl)
    {
        stEvtMixCtlSharedData *pEVS;

        if (m_ObjectIndex != 0)
        {
            pEVS = m_pFirstInstance->m_MixStateParams.pEvtMixCtlProc[liCtl].pData_S;
        }
        else
        {
            pEVS = m_pNFSMixMap->GetNextEvtMixCtlShared(true);
            pEVS->pMapParms = pEvtMixParams;
        }

        stEvtMixCtlProc *pEVP = m_pNFSMixMap->GetNextEvtMixCtlProc(true);
        stEvtMixCtlUniqueData *pEVU = m_pNFSMixMap->GetNextEvtMixCtlUnique(true);
        pEVP->pData_S = pEVS;

        // The envelope type is in bits 24-27 of the control ID; its times (low 12 bits of the parameters)
        // must not be zero.
        switch ((pEVS->pMapParms->nEVTCTLID >> 24) & 0xF)
        {
        case DMENV_AR:
        case DMENV_ATR:
            if ((pEVS->pMapParms->nParam_00 & 0xFFF) == 0)
            {
                pEVS->pMapParms->nParam_00 |= 1;
            }

            if ((pEVP->pData_S->pMapParms->nParam_02 & 0xFFF) == 0)
            {
                pEVP->pData_S->pMapParms->nParam_02 |= 1;
            }
            break;

        case DMENV_ASR:
            if ((pEVS->pMapParms->nParam_00 & 0xFFF) == 0)
            {
                pEVS->pMapParms->nParam_00 |= 1;
            }

            if ((pEVP->pData_S->pMapParms->nParam_01 & 0xFFF) == 0)
            {
                pEVP->pData_S->pMapParms->nParam_01 |= 1;
            }

            if ((pEVP->pData_S->pMapParms->nParam_02 & 0xFFF) == 0)
            {
                pEVP->pData_S->pMapParms->nParam_02 |= 1;
            }
            break;

        default:
            break;
        }

        pEVP->pData_S->nOffset = 0;
        pEVP->pData_S->nRatio = 0;

        if ((pEVP->pData_S->pMapParms->nUScaleCntSwing & 0x8000) == 0)
        {
            pEVP->pData_S->nOffset = pEVP->pData_S->pMapParms->nUScaleCntSwing & 0x7FFF;
            pEVP->pData_S->nRatio = kQ15FullScale - NFSMixShape::GetQ15FromHundredthsdB(-pEVP->pData_S->nOffset);
        }
        else
        {
            pEVP->pData_S->nRatio = kQ15FullScale -
                                      NFSMixShape::GetQ15FromHundredthsdB(pEVP->pData_S->pMapParms->nUScaleCntSwing | 0xFFFF0000);
        }

        pEVP->pData_U = pEVU;
        pEVU->ClearAll();

        // The trigger's ID (with this copy's object index) until ConnectMixMap points it at the trigger.
        pEVU->pTriggerPtr = (int *)((m_ObjectIndex << kObjIndexShift) | pEVS->pMapParms->nTriggerID);
        pEVU->ppScaleRatios = (int **)m_pNFSMixMap->AddScaleIDs(pEVS->pMapParms, m_ObjectIndex);
        m_EvtMixCtlsAdded++;

        // Next control: past its six words and its scale IDs (count in bits 16-19 of the second word).
        pEvtMixParams = (stMixEvtParams *)((int *)pEvtMixParams + ((pEVS->pMapParms->nUScaleCntSwing >> 16) & 0xF) + 6);
    }
}

/**
  \brief Creates the state's 3D mix controls: the first copy creates the shared data, every copy its unique
         data (no rolloff, no doppler, its input ID and the ID of its sound control input).
*/
// 0x831C9198
void NFSMixMapState::Create3DMixCtls()
{
    stMixMapStateHdr *lpStateHdr = m_pMMStateHdr;

    m_3DMixCtlsAdded = 0;

    if (lpStateHdr->Offset3DMixCtlData < 0)
    {
        return;
    }

    m_p3DMixCtlHdr = (st3DMixCtlHdr *)((char *)lpStateHdr + lpStateHdr->Offset3DMixCtlData);

    if (m_p3DMixCtlHdr->Num3DMixCtls <= 0)
    {
        return;
    }

    st3DMixCtlParams *p3DMixCtlParams = (st3DMixCtlParams *)(m_p3DMixCtlHdr + 1);
    m_MixStateParams.p3DMixCtlProc = m_pNFSMixMap->GetNext3DMixCtlProc(false);

    for (int liCtl = 0; liCtl < m_p3DMixCtlHdr->Num3DMixCtls; ++liCtl)
    {
        st3DMixCtlSharedData *p3DSD;

        if (m_ObjectIndex != 0)
        {
            p3DSD = m_pFirstInstance->m_MixStateParams.p3DMixCtlProc[liCtl].p3DMixCtlData_S;
        }
        else
        {
            p3DSD = m_pNFSMixMap->GetNext3DMixCtlShared(true);
            p3DSD->pMapParams = p3DMixCtlParams;
            p3DSD->msSinceCamTrans = 0;
            p3DSD->CurCamState = 0;
            p3DSD->PrevCamState = 0;
        }

        st3DMixCtlProc *p3DCP = m_pNFSMixMap->GetNext3DMixCtlProc(true);
        st3DMixCtlUniqueData *p3DUD = m_pNFSMixMap->GetNext3DMixCtlUnique(true);
        p3DCP->p3DMixCtlData_S = p3DSD;
        p3DSD->pCurStateParams = &p3DMixCtlParams->StateParams;
        p3DCP->p3DMixCtlData_U = p3DUD;

        p3DUD->azimuth = 0;
        p3DCP->p3DMixCtlData_U->dBRolloff = 0;
        p3DCP->p3DMixCtlData_U->q15Rolloff = kQ15FullScale;
        p3DCP->p3DMixCtlData_U->DopplerCents = 0;
        p3DCP->p3DMixCtlData_U->fPrevDeltaDist = 1.0f;
        p3DCP->p3DMixCtlData_U->fPrevDist = 1.0f;

        // This copy's input ID, and the ID of the sound control input it reads (connected later).
        p3DCP->p3DMixCtlData_U->nINPUTID = (p3DCP->p3DMixCtlData_S->pMapParams->nINPUTID & ~kObjIndexMask) |
                                            (m_ObjectIndex << kObjIndexShift);
        p3DCP->p3DMixCtlData_U->pInputs = (int *)(((m_ObjectIndex << kObjIndexShift) & 0x1FFFF800) | MIX_OBJ_TYPE_SFXCTL |
                                                   (p3DCP->p3DMixCtlData_S->pMapParams->nINPUTID & ~MIX_OBJ_TYPE_MASK));
        m_3DMixCtlsAdded++;

        // Next control: past its input ID and its camera states (count in bits 24-27 of the ID).
        p3DMixCtlParams = (st3DMixCtlParams *)((char *)p3DMixCtlParams + sizeof(int) +
                                        ((p3DMixCtlParams->nINPUTID >> 24) & 0xF) * sizeof(st3DStateParams));
    }
}

/**
  \brief Builds each sub mix channel's input ID list: an input of this state is this copy's, an input of
         another state is repeated for every copy of that state.
*/
// 0x831C9340
void NFSMixMapState::InitializeSubChannels()
{
    for (int liChannel = 0; liChannel < m_SubMixChannelsAdded; ++liChannel)
    {
        stSubMixChProc *psbmxchproc = &m_MixStateParams.pSubMixChProcs[liChannel];
        stSubMixChParams *lpParams = psbmxchproc->pMixChData_S->pMapParams;
        const int *lpInputId = (const int *)(lpParams + 1);
        int liNumInputs = 0;

        const int liNumIds = (lpParams->MIXCHID & MIXCHID_NUM_INPUTS_MASK) >> 16;

        for (int liId = 0; liId < liNumIds; ++liId)
        {
            const int liInputId = *lpInputId++;
            const int liState = (liInputId >> 16) & 0xFF;

            if (liState == m_StateIndex)
            {
                liNumInputs++;
            }
            else
            {
                liNumInputs += m_pNFSMixMap->m_StateRefCount[liState];
            }
        }

        psbmxchproc->pMixChData_U->pInputs = m_pNFSMixMap->GetSubChannelInputPtr(liNumInputs);
        psbmxchproc->pMixChData_S->NumInputs = liNumInputs;

        int *lpInputs = psbmxchproc->pMixChData_U->pInputs;
        lpInputId = (const int *)(psbmxchproc->pMixChData_S->pMapParams + 1);

        for (int liInput = 0; liInput < liNumInputs; ++liInput)
        {
            const int liInputId = *lpInputId & ~kObjIndexMask;
            const int liState = (*lpInputId++ >> 16) & 0xFF;

            if (liState == m_StateIndex)
            {
                *lpInputs++ = (m_ObjectIndex << kObjIndexShift) | liInputId;
            }
            else
            {
                // One input per copy of the other state (the loop's increment counts one of them).
                liInput--;

                for (int liCopy = 0; liCopy < m_pNFSMixMap->m_StateRefCount[liState]; ++liCopy)
                {
                    *lpInputs++ = (liCopy << kObjIndexShift) | liInputId;
                    liInput++;
                }
            }
        }
    }
}

/**
  \brief Builds each master mix channel's input lists as InitializeSubChannels does, with the 3D mix control
         inputs (which come first in the map data) in a list of their own after the others; also gives each
         channel its presets.
*/
// 0x831C94B8
void NFSMixMapState::InitializeMasterChannels()
{
    int *lpPresets = (int *)((char *)m_pMMStateHdr + m_pMMStateHdr->OffsetPresetData);

    for (int liChannel = 0; liChannel < m_MasterChannelsAdded; ++liChannel)
    {
        int liNumInputs = 0;
        int liNum3DInputs = 0;
        stMasterMixChProc *pmstmxchproc = &m_MixStateParams.pMasterMixChProcs[liChannel];
        stMasterMixChParams *lpParams = pmstmxchproc->pMixChData_S->pMapParams;
        const int *lpInputId = (const int *)(lpParams + 1);
        const int liNumIds = (lpParams->MIXCHID & MIXCHID_NUM_INPUTS_MASK) >> 16;

        pmstmxchproc->pMixChData_S->pPRESETS = lpPresets;
        const int liNumPresets = *lpPresets & 0xFF;

        for (int liId = 0; liId < liNumIds; ++liId)
        {
            const int liInputId = *lpInputId++;

            if ((liInputId & MIX_OBJ_TYPE_MASK) == MIX_OBJ_TYPE_3DMIXCTL)
            {
                liNum3DInputs++;
            }
            else
            {
                const int liState = (liInputId >> 16) & 0xFF;

                if (liState == m_StateIndex)
                {
                    liNumInputs++;
                }
                else
                {
                    liNumInputs += m_pNFSMixMap->m_StateRefCount[liState];
                }
            }
        }

        pmstmxchproc->pMixChData_U->pInputs = m_pNFSMixMap->GetMasterChannelInputPtr(liNum3DInputs + liNumInputs);

        if (liNum3DInputs > 0)
        {
            pmstmxchproc->pMixChData_U->p3DData = (st3DMixCtlProc **)(pmstmxchproc->pMixChData_U->pInputs + liNumInputs);
        }
        else
        {
            pmstmxchproc->pMixChData_U->p3DData = NULL;
        }

        pmstmxchproc->pMixChData_S->NumInputs = (liNum3DInputs << 16) | liNumInputs;

        // The 3D inputs: this copy's.
        int *lp3DInputs = (int *)pmstmxchproc->pMixChData_U->p3DData;
        lpInputId = (const int *)(pmstmxchproc->pMixChData_S->pMapParams + 1);

        for (int liId = 0; liId < liNum3DInputs; ++liId)
        {
            *lp3DInputs++ = (*lpInputId++ & ~kObjIndexMask) | (m_ObjectIndex << kObjIndexShift);
        }

        int *lpInputs = pmstmxchproc->pMixChData_U->pInputs;

        for (int liInput = 0; liInput < liNumInputs; ++liInput)
        {
            const int liInputId = *lpInputId & ~kObjIndexMask;
            const int liState = (*lpInputId++ >> 16) & 0xFF;

            if (liState == m_StateIndex)
            {
                *lpInputs++ = (m_ObjectIndex << kObjIndexShift) | liInputId;
            }
            else
            {
                liInput--;

                for (int liCopy = 0; liCopy < m_pNFSMixMap->m_StateRefCount[liState]; ++liCopy)
                {
                    *lpInputs++ = (liCopy << kObjIndexShift) | liInputId;
                    liInput++;
                }
            }
        }

        // Next channel's presets: past the count and the presets.
        lpPresets += liNumPresets + 1;
    }
}

/**
  \brief The map an ID's map field (bits 20-23) names: 0 the master map, 2 the secondary map, anything
         else this state's map.
  \param id  The ID.
*/
// 0x831C96E0
NFSMixMap *NFSMixMapState::GetConnectMap(int id)
{
    const int liMap = (id >> 20) & 0xF;

    if (liMap == 0)
    {
        return m_pNFSMixMap->GetMasterMixMap();
    }

    if ((liMap & 1) != 1 && liMap == 2)
    {
        return m_pNFSMixMap->GetSecondaryMap();
    }

    return m_pNFSMixMap;
}

// 0x831C9720
void NFSMixMapState::UpdateState(float dt)
{
}

// 0x831C9728
void NFSMixMapState::ProcessMixMap(float dt)
{
}

// 0x831C9730
NFSMixMapState *NFSMixMapState::GetMixMapProcAddress()
{
    return this;
}

/**
  \brief A copy of the state.
  \param refcnt  The copy's object index.
*/
// 0x831C9738
NFSMixMapState *NFSMixMapState::GetMixMapProc(int refcnt)
{
    return m_pFirstInstance + refcnt;
}

// 0x831C9750
void NFSMixMapState::SetFirstStateInst(NFSMixMapState *pFirstInstance)
{
    m_pFirstInstance = pFirstInstance;
}

/**
  \brief Adds a copy of the state: object 0 is this state itself, later objects take the map's next state.
  \param objnum  The copy's object index.
  \param pinst0  The first copy.
*/
// 0x831C9758
void NFSMixMapState::AddMixState(int objnum, NFSMixMapState *pinst0)
{
    m_pFirstInstance = pinst0;

    if (objnum == 0)
    {
        Initialize(m_pNFSMixMap, m_StateIndex, 1, 0);
    }
    else
    {
        NFSMixMapState *pstates = m_pNFSMixMap->GetNextMapState(true);
        pstates->m_pFirstInstance = pinst0;
        pstates->Initialize(m_pNFSMixMap, m_StateIndex, 1, objnum);
    }
}

// 0x831C97C0
void NFSMixMapState::RemoveState()
{
    m_pFirstInstance = NULL;
}
