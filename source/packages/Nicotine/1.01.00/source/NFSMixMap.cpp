// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSMixMap: the Nicotine mixer's mix map. Parses the map data the game loads, allocates the memory blocks of
/// every mix object, creates the states, connects the objects to each other and to the sound objects' DMixIO,
/// and runs the per-frame update of curves, mix controls, 3D mix controls, event envelopes and mix channels.
/// The library shipped without debug info, so this file was rebuilt from the binary (names of locals are
/// reconstructions or the Skate 2 PDB's; the definition order follows the Skate 2 PDB's lines, Nicotine 1.02.00).

#include "NFSMixMap.hpp"
#include "NFSMixMapState.hpp"
#include "NFSMixMaster.hpp"
#include "mixermembase.hpp"
#include "nicotine/dmixio.hpp"
#include "nicotine/NFSMixerDefines.hpp"
#include "nicotine/nfsmixshape.hpp"
#include <new>

/// Full scale of a Q15 level.
enum { kQ15FullScale = 0x7FFF };

/// Silence in hundredths of dB (-100 dB).
enum { kSilencedB = -10000 };

/// Fields of an object ID shared by every mix object: the state (bits 16-23) and the copy of the state (bits 11-15).
enum
{
    kStateShift = 16,
    kStateMask = 0xFF,
    kObjIndexShift = 11,
    kObjIndexMask = 0x1F
};

/// The bits of a SFX or SFX control input ID that name its DMixIO: everything but the curve type and the input
/// slot (SFXIN_CURVETYPE_MASK, SFXIN_INPUT_MASK).
#define DMIXIO_ID_MASK ((int)0xE0FFFFF0)

/// Ints in one DMixIO input block (DMix3DIO::eTP3DPosInputs) and in one sound object's channel outputs.
enum { kInputsPerBlock = 16 };

/// Slot of a DMixIO input block whose flags say whether the DMixIO is connected (bit 0), and, for 3D inputs,
/// whether the player (bit 31) or camera (bit 30) velocity input is invalid.
enum
{
    kConnectedSlot = 15,
    kConnectedFlag = 1,
    kPlayerVelocityInvalid = 0x80000000,
    kCameraVelocityInvalid = 0x40000000
};

/// Envelope times in the map data are 12-bit counts of 60 Hz ticks; envelopes shorter than one tick jump.
#define ENV_MS_PER_TICK 16.66667f
#define ENV_MIN_MS 16.666f

/// Unity gain of a mix scale (unused).
int nUnityMixScale = 0x7FFF;

/// Frame time the mix updates are scaled to (one NTSC frame).
float F_DT_FRAME_LOCK = 0.0333667f;

/// How much of the change of a doppler shift is applied per update.
float DOPPLER_SMOOTHING_FACTOR = 0.2f;

int DEBUG_EVTMIXCTL;
int DEBUG_MIXER_BAIL;
int nDBGP_DYNMIX;
int nDBGP_DYNMIX_SUBS;

/// Output and input blocks of an unconnected DMixIO (unused).
int g_DMIX_DummyOutputBlock[16];
int g_DMIX_DummyInputBlock[16];

int dmxdbgprintctl;

/// Input of every curve whose source object does not exist.
int DUMMYINPUT;

// 0x831C35C8
NFSMixMap::NFSMixMap()
{
}

// 0x831C35D8
NFSMixMap::~NFSMixMap()
{
}

/**
  \brief Attaches the map to its master: no state copies yet, unity frame time ratios.
  \param pmaster  The mixer's master.
*/
// 0x831C35E8
void NFSMixMap::Init(NFSMixMaster *pmaster)
{
    m_pNFSMixMaster = pmaster;
    m_fDeltaTimeRatio[1] = 1.0f;
    m_fDeltaTimeRatio[0] = 1.0f;
    m_pStateProcs = NULL;
    m_nStateMapCount = 0;
    mNumStates = pmaster->GetNumStates();
}

/**
  \brief Frees every memory block of the map.
*/
// 0x831C5EF0
void NFSMixMap::DestroyMainMixMap()
{
    pAllocator->Free(m_pStateProcs);
    m_pStateProcs = NULL;
    pAllocator->Free(m_pMasterChannelInputs);
    m_pMasterChannelInputs = NULL;
    pAllocator->Free(m_pSubChannelInputs);
    m_pSubChannelInputs = NULL;
    pAllocator->Free(m_pMasterChannelOutputArrayBlock);
    m_pMasterChannelOutputArrayBlock = NULL;
    pAllocator->Free(m_pStateProcMemBlock);
    m_pStateProcMemBlock = NULL;
    pAllocator->Free(m_pScalePtrArray);
    m_pScalePtrArray = NULL;
    pAllocator->Free(m_pCurveDataArray);
    m_pCurveDataArray = NULL;
    pAllocator->Free(m_pMixCtlData_S);
    m_pMixCtlData_S = NULL;
    pAllocator->Free(m_pMixCtlData_U);
    m_pMixCtlData_U = NULL;
    pAllocator->Free(m_pMixCtlProc);
    m_pMixCtlProc = NULL;
    pAllocator->Free(m_pSubChData_S);
    m_pSubChData_S = NULL;
    pAllocator->Free(m_pSubChData_U);
    m_pSubChData_U = NULL;
    pAllocator->Free(m_pSubChProc);
    m_pSubChProc = NULL;
    pAllocator->Free(m_pMasterChData_S);
    m_pMasterChData_S = NULL;
    pAllocator->Free(m_pMasterChData_U);
    m_pMasterChData_U = NULL;
    pAllocator->Free(m_pMasterChProc);
    m_pMasterChProc = NULL;
    pAllocator->Free(m_p3DMixCtlData_S);
    m_p3DMixCtlData_S = NULL;
    pAllocator->Free(m_p3DMixCtlData_U);
    m_p3DMixCtlData_U = NULL;
    pAllocator->Free(m_p3DMixCtlProc);
    m_p3DMixCtlProc = NULL;
    pAllocator->Free(m_pEvtMixCtlData_S);
    m_pEvtMixCtlData_S = NULL;
    pAllocator->Free(m_pEvtMixCtlData_U);
    m_pEvtMixCtlData_U = NULL;
    pAllocator->Free(m_pEvtMixCtlProc);
    m_pEvtMixCtlProc = NULL;
    pAllocator->Free(m_pDynMixInputBlocks);
    m_pDynMixInputBlocks = NULL;
    pAllocator->Free(m_pDMixIOObj);
    m_pDMixIOObj = NULL;
    pAllocator->Free(m_pDMixIOMemBlock);
    m_pDMixIOMemBlock = NULL;
}

/**
  \brief Sets the mixer interface the map connects DMixIO objects to and prints through.
  \param pMixerInterface  The dynamic mixer.
*/
// 0x831C3618
void NFSMixMap::AssignSFXCallbacks(Nicotine::IDynamicMixer *pMixerInterface)
{
    mpMixerInterface = pMixerInterface;
}

/**
  \brief Gives a sound object's DMixIO its output block: the DMixIO of the ID if the map has one (its output
         block is set only once), else the next free DMixIO, which gets the ID and is connected to the mixer.
  \param id   The sound object's mixer ID (a master channel's output ID).
  \param ptr  The output block.
  \return     true.
*/
// 0x831C3620
bool NFSMixMap::SETSFXID(int id, int *ptr)
{
    bool bfound = false;
    const unsigned int dmixid = id & DMIXIO_ID_MASK;
    int n;

    for (n = 0; n < m_nAssignedDMixIOBlocks; ++n)
    {
        if (m_pDMixIOObj[n]->GetDMixID() == dmixid)
        {
            bfound = true;
            break;
        }
    }

    if (!bfound)
    {
        m_nAssignedDMixIOBlocks++;
        m_pDMixIOObj[n]->SetDMixOutputPtr(ptr);
        m_pDMixIOObj[n]->SetDMixID(dmixid);
        mpMixerInterface->ConnectDMixIO(m_pDMixIOObj[n]);
        return true;
    }

    // A DMixIO assigned by GetObjectPtr has an input block only.
    if (m_pDMixIOObj[n]->GetDMixOutputPtr() == NULL)
    {
        m_pDMixIOObj[n]->SetDMixOutputPtr(ptr);
    }

    return true;
}

/**
  \brief Starts the map from the game's map data: no state copies yet, then counts what the map needs.
  \param pmixmap        The map data (a stMixMapHeader first).
  \param pMasterMixMap  The map this one is a secondary map of, or NULL.
*/
// 0x831C86B0
void NFSMixMap::InitMixMap(int *pmixmap, NFSMixMap *pMasterMixMap)
{
    m_pMasterMixMap = pMasterMixMap;
    m_pMixMap = pmixmap;
    m_pMMHdr = (stMixMapHeader *)pmixmap;
    m_MapType = m_pMMHdr->MixMapID;

    for (int n = 0; n < m_pMMHdr->NumStates; ++n)
    {
        m_StateRefCount[n] = 0;
    }

    PreProcessMixMap();
}

/**
  \brief Clears every count, offset and memory block pointer of the map.
*/
// 0x831C3730
void NFSMixMap::ResetMapData()
{
    m_nAssignedMixMapStates = 0;
    m_MixCtlsAdded = 0;
    m_SharedMixCtlCount = 0;
    m_nAssignedMixCtlProc = 0;
    m_AssignedMixCtlsShared = 0;
    m_AssignedMixCtlsUnique = 0;
    m_ScaleParamsAdded = 0;
    m_ScaleParamsIDCount = 0;

    for (int n = 0; n < MAX_SHAPE_TYPES; ++n)
    {
        m_CurveProcsTotal[n][0] = 0;
        m_CurveProcsTotal[n][1] = 0;
    }

    m_3DMixCtlsAdded = 0;
    m_EventCtlsAdded = 0;
    m_nAssignedDMixIOBlocks = 0;
    m_nAssignedDMix3DIOBlocks = 0;
    m_nAssignedInputBlocks = 0;
    m_nAssigned3DMixCtlProc = 0;
    m_nAssigned3DMixCtlShared = 0;
    m_nAssigned3DMixCtlUnique = 0;
    m_nAssignedEvtMixCtlProc = 0;
    m_nAssignedEvtMixCtlShared = 0;
    m_nAssignedEvtMixCtlUnique = 0;
    m_PrevCamState = 0;
    m_CurCamState = 0;
    m_Shared3DMixCtlCount = 0;
    m_SharedEvtMixCtlCount = 0;
    m_SubMixChannelsAdded = 0;
    m_SharedSubMixCount = 0;
    m_nAssignedSubMixProc = 0;
    m_nAssignedSubMixShared = 0;
    m_nAssignedSubMixUnique = 0;
    m_MasterChannelsAdded = 0;
    m_SharedMasterMixCount = 0;
    m_nAssignedMasterMixProc = 0;
    m_nAssignedMasterMixShared = 0;
    m_nAssignedMasterMixUnique = 0;
    m_CurrentStateProcBlockOffset = 0;
    m_nTotalMasterChannelInputs = 0;
    m_CurrentMasterInputBlockOffset = 0;
    m_CurrentSubInputBlockOffset = 0;
    m_CurrentMasterOutputBlockOffset = 0;
    m_CurrentMasterChannelPtrBlockOffset = 0;
    m_CurrentSubChannelPtrBlockOffset = 0;
    m_Current3DMixCtlPtrBlockOffset = 0;
    m_CurrentEvtMixCtlPtrBlockOffset = 0;
    m_nTotalMasterChannel3DOutputs = 0;
    m_nTotalSubChannelInputs = 0;
    m_nTotalSubChannel3DOutputs = 0;
    m_nTotalUniqueMasterChannels = 0;
    m_SFXOBJsAdded = 0;
    m_SFXCTLsAdded = 0;
    m_DataProcsAdded = 0;
    m_n3DCamStatesAdded = 0;
    m_SharedMixCtlsAssigned = 0;
    m_UniqueMixCtlsAssigned = 0;
    m_CurveProcsAdded = 0;
    m_CurrentMasterInputOffset = 0;
    m_CurrentSubInputOffset = 0;
    m_pStateProcMemBlock = NULL;
    m_pDynMixInputBlocks = NULL;
    m_pScalePtrArray = NULL;
    m_pCurveDataArray = NULL;
    m_pMixCtlData_S = NULL;
    m_pMixCtlData_U = NULL;
    m_pMixCtlProc = NULL;
    m_pEvtMixCtlProc = NULL;
    m_pEvtMixCtlData_S = NULL;
    m_pEvtMixCtlData_U = NULL;
    m_p3DMixCtlProc = NULL;
    m_p3DMixCtlData_S = NULL;
    m_p3DMixCtlData_U = NULL;
    m_pSubChData_S = NULL;
    m_pSubChData_U = NULL;
    m_pSubChProc = NULL;
    m_pMasterChData_S = NULL;
    m_pMasterChData_U = NULL;
    m_pMasterChProc = NULL;
    m_pMasterChannelInputs = NULL;
    m_pSubChannelInputs = NULL;
    m_pMasterChannelOutputArrayBlock = NULL;
}

/**
  \brief Asks the game how many copies of each state the map needs (none for a state the map data leaves out).
*/
// 0x831C3890
void NFSMixMap::SetupStateRefCount()
{
    int *pStateOffsetTable = (int *)((char *)m_pMMHdr + m_pMMHdr->StateTableOffset);

    for (int nstate = 0; nstate < m_pMMHdr->NumStates; ++nstate)
    {
        m_StateRefCount[nstate] = 0;

        if (pStateOffsetTable[nstate] != -1)
        {
            m_StateRefCount[nstate] = mpMixerInterface->GetStateCount(nstate);
        }
    }
}

/**
  \brief Counts the objects of every state times its copies, the scale inputs (an input from another state
         counts once per copy of that state), the unique curves of each shape and the channel inputs.
*/
// 0x831C6738
void NFSMixMap::PreProcessMixMap()
{
    if (dmxdbgprintctl & Nicotine::DMX_DBG_ALLOC_PARSE)
    {
        mpMixerInterface->DMixPrintf("NFSMixMap::PreProcessMixMap() Entered\n");
    }

    stMixMapHeader *pmmhdr = (stMixMapHeader *)m_pMixMap;
    int *pstateoffsets = (int *)((char *)pmmhdr + pmmhdr->StateTableOffset);

    ResetMapData();
    SetupStateRefCount();
    m_nStateMapCount = 0;

    for (int nstate = 0; nstate < pmmhdr->NumStates; ++nstate)
    {
        const int ncopies = m_StateRefCount[nstate];

        if (pstateoffsets[nstate] != -1)
        {
            stMixMapStateHdr *pmmsthdr = (stMixMapStateHdr *)((char *)pmmhdr + pstateoffsets[nstate]);
            m_nStateMapCount += m_StateRefCount[nstate];

            if (dmxdbgprintctl & Nicotine::DMX_DBG_ALLOC_PARSE)
            {
                mpMixerInterface->DMixPrintf("NFSMixMap::PreProcessMixMap(): State: %d, State Instances: %d, m_nStateMapCount: %d \n",
                                             nstate, m_StateRefCount[nstate], m_nStateMapCount);
            }

            if (pmmsthdr->OffsetMixCtlData != -1)
            {
                stMixCtlHdr *pmctlhdr = (stMixCtlHdr *)((char *)pmmsthdr + pmmsthdr->OffsetMixCtlData);
                // The input IDs seen so far: a curve is made once per unique input.
                int *pinputids = (int *)Alloc(pmctlhdr->NumMixCtls * sizeof(int), "Temp MIXMAP ALLOC", false);
                stMixCtlParams *pctlparms = (stMixCtlParams *)(pmctlhdr + 1);

                m_MixCtlsAdded += pmctlhdr->NumMixCtls * m_StateRefCount[nstate];
                m_SharedMixCtlCount += pmctlhdr->NumMixCtls;
                m_DataProcsAdded += pmctlhdr->NumNewMixDataProcs * m_StateRefCount[nstate];

                for (int nctl = 0; nctl < pmctlhdr->NumMixCtls; ++nctl)
                {
                    const int nscales = (pctlparms->nUScaleCntSwing >> 16) & 0xF;
                    const int ncurvetype = (pctlparms->nINPUTID & MIXCTLIN_CURVETYPE_MASK) >> 24;
                    bool bnewcurve = true;

                    pinputids[nctl] = pctlparms->nINPUTID;

                    for (int n = 0; n < nctl; ++n)
                    {
                        if (pinputids[n] == pctlparms->nINPUTID)
                        {
                            bnewcurve = false;
                        }
                    }

                    if (bnewcurve == true)
                    {
                        m_CurveProcsTotal[ncurvetype][0] += m_StateRefCount[nstate];
                    }

                    int *pscaleids = (int *)(pctlparms + 1);
                    int nscaleinputs = 0;

                    for (int n = 0; n < nscales; ++n)
                    {
                        const int nscalestate = (pscaleids[n] >> kStateShift) & kStateMask;

                        if (nscalestate != nstate)
                        {
                            nscaleinputs += m_StateRefCount[nscalestate];
                        }
                        else
                        {
                            nscaleinputs++;
                        }
                    }

                    m_ScaleParamsAdded += m_StateRefCount[nstate] * nscaleinputs;
                    pctlparms = (stMixCtlParams *)(pscaleids + nscales);
                }

                pAllocator->Free(pinputids);
            }

            if (pmmsthdr->Offset3DMixCtlData != -1)
            {
                st3DMixCtlHdr *p3dhdr = (st3DMixCtlHdr *)((char *)pmmsthdr + pmmsthdr->Offset3DMixCtlData);
                st3DStateParams *pcamstates = (st3DStateParams *)(p3dhdr + 1);
                int ncamstates = 0;
                const int n3dmixctls = p3dhdr->Num3DMixCtls & 0xFF;

                m_Shared3DMixCtlCount += n3dmixctls;
                m_3DMixCtlsAdded += m_StateRefCount[nstate] * n3dmixctls;

                // Each 3D mix control is followed by one st3DStateParams per camera state.
                for (int n = 0; n < p3dhdr->Num3DMixCtls; ++n)
                {
                    const int ncams = ((unsigned char *)pcamstates)[0] & 0xF;
                    ncamstates += ncams;
                    pcamstates += ncams;
                }

                m_n3DCamStatesAdded += ncamstates;
            }

            if (pmmsthdr->OffsetEventCtlData != -1)
            {
                stMixEventHdr *pevthdr = (stMixEventHdr *)((char *)pmmsthdr + pmmsthdr->OffsetEventCtlData);
                stMixEvtParams *pctlparms = (stMixEvtParams *)(pevthdr + 1);
                int nscaleinputs = 0;

                m_EventCtlsAdded += m_StateRefCount[nstate] * pevthdr->NumEvents;
                m_SharedEvtMixCtlCount += pevthdr->NumEvents;

                for (int nevt = 0; nevt < pevthdr->NumEvents; ++nevt)
                {
                    const int nscales = (pctlparms->nUScaleCntSwing >> 16) & 0xF;
                    int *pscaleids = (int *)(pctlparms + 1);

                    for (int n = 0; n < nscales; ++n)
                    {
                        const int nscalestate = (pscaleids[n] >> kStateShift) & kStateMask;

                        if (nscalestate != nstate)
                        {
                            nscaleinputs += m_StateRefCount[nscalestate];
                        }
                        else
                        {
                            nscaleinputs++;
                        }
                    }

                    pctlparms = (stMixEvtParams *)(pscaleids + nscales);
                }

                m_ScaleParamsAdded += m_StateRefCount[nstate] * nscaleinputs;
            }

            if (pmmsthdr->OffsetSubMixData != -1)
            {
                stMixChHdr *psubhdr = (stMixChHdr *)((char *)pmmsthdr + pmmsthdr->OffsetSubMixData);
                // Each channel: its ID (input count in bits 16-23), swing, then its input IDs.
                int *pdata = (int *)(psubhdr + 1);

                m_SharedSubMixCount += psubhdr->NumMixChannels;
                m_SubMixChannelsAdded += psubhdr->NumMixChannels * m_StateRefCount[nstate];

                for (int nch = 0; nch < psubhdr->NumMixChannels; ++nch)
                {
                    int nchinputs = 0;
                    const int ninputs = (*pdata & MIXCHID_NUM_INPUTS_MASK) >> 16;

                    pdata += 2;

                    for (int n = 0; n < ninputs; ++n, ++pdata)
                    {
                        const int ninputstate = (*pdata >> kStateShift) & kStateMask;

                        if (ninputstate != nstate)
                        {
                            nchinputs += m_StateRefCount[ninputstate];
                        }
                        else
                        {
                            nchinputs++;
                        }
                    }

                    m_nTotalSubChannelInputs += m_StateRefCount[nstate] * nchinputs;
                }
            }

            if (pmmsthdr->OffsetMasterMixData != -1)
            {
                stMixChHdr *pmasterhdr = (stMixChHdr *)((char *)pmmsthdr + pmmsthdr->OffsetMasterMixData);
                // Each channel: its ID (input count in bits 16-23), mix data and SFX object, then its input IDs.
                int *pdata = (int *)(pmasterhdr + 1);

                m_nTotalUniqueMasterChannels += (m_StateRefCount[nstate] + 1) * pmasterhdr->NumUniqueSFXOBJs;
                m_SharedMasterMixCount += pmasterhdr->NumMixChannels;
                m_MasterChannelsAdded += pmasterhdr->NumMixChannels * m_StateRefCount[nstate];

                for (int nch = 0; nch < pmasterhdr->NumMixChannels; ++nch)
                {
                    int nchinputs = 0;
                    const int ninputs = (*pdata & MIXCHID_NUM_INPUTS_MASK) >> 16;

                    pdata += 3;

                    for (int n = 0; n < ninputs; ++n, ++pdata)
                    {
                        const int ninputstate = (*pdata >> kStateShift) & kStateMask;

                        if (ninputstate != nstate)
                        {
                            nchinputs += m_StateRefCount[ninputstate];
                        }
                        else
                        {
                            nchinputs++;
                        }
                    }

                    m_nTotalMasterChannelInputs += m_StateRefCount[nstate] * nchinputs;
                }
            }
        }

        if (dmxdbgprintctl & Nicotine::DMX_DBG_ALLOC)
        {
            mpMixerInterface->DMixPrintf("This State Has:\n"
                                         "    %d Instances,\n"
                                         "    %d MixCtls,\n"
                                         "    %d 3DMixCtls,\n"
                                         "    %d EvtMixCtls,\n"
                                         "     %dSubChannels,\n"
                                         "     %d Master Channels,\n"
                                         "     %d Scale Inputs \n",
                                         m_StateRefCount[nstate], m_MixCtlsAdded, m_3DMixCtlsAdded, m_EventCtlsAdded,
                                         m_SubMixChannelsAdded, m_MasterChannelsAdded, m_ScaleParamsAdded);
        }
    }

    for (int n = 0; n < MAX_SHAPE_TYPES; ++n)
    {
        m_CurveProcsAdded += m_CurveProcsTotal[n][0];
    }
}

/**
  \brief Allocates the memory blocks of every object PreProcessMixMap counted and constructs the state copies.
*/
// 0x831C6DB8
void NFSMixMap::AllocateMixerMemory()
{
    if (m_pStateProcs == NULL)
    {
        m_pStateProcs = (NFSMixMapState **)Alloc(m_pMMHdr->NumStates * sizeof(NFSMixMapState *), "Dyn Mix Proc Array", false);
    }

    for (int n = 0; n < m_pMMHdr->NumStates; ++n)
    {
        m_pStateProcs[n] = NULL;
    }

    m_pMasterChannelInputs = (int *)Alloc(m_nTotalMasterChannelInputs * sizeof(int), "Master Channel Input Array Block", false);
    m_pSubChannelInputs = (int *)Alloc(m_nTotalSubChannelInputs * sizeof(int), "Sub Channel Input Array Block", false);
    m_pMasterChannelOutputArrayBlock = (int *)Alloc(m_nTotalUniqueMasterChannels * kInputsPerBlock * sizeof(int),
                                                    "Master Channel Output Array Block", false);
    m_pStateProcMemBlock = (NFSMixMapState **)Alloc(m_nStateMapCount * sizeof(NFSMixMapState), "NFSMixMapState Object Memory", false);

    // The copies of the states are constructed in place; GetNextMapState hands them out.
    for (int n = 0; n < m_nStateMapCount; ++n)
    {
        NFSMixMapState *pstate = (NFSMixMapState *)((char *)m_pStateProcMemBlock + n * sizeof(NFSMixMapState));
        pstate->NFSMixMapState::NFSMixMapState();
    }

    m_pScalePtrArray = (int **)Alloc(m_ScaleParamsAdded * sizeof(int *), "Scale Input Ptr Array Block", false);
    m_pCurveDataArray = (stCurveDataProc *)Alloc(m_CurveProcsAdded * sizeof(stCurveDataProc), "Curve Proc Data Array", false);
    m_pMixCtlData_S = (stMixCtlSharedData *)Alloc(m_SharedMixCtlCount * sizeof(stMixCtlSharedData), "NFSMixCtl Shared Data Array", false);
    m_pMixCtlData_U = (stMixCtlUniqueData *)Alloc(m_MixCtlsAdded * sizeof(stMixCtlUniqueData), "NFSMixCtl Unique Data Array", false);
    m_pMixCtlProc = (stMixCtlProc *)Alloc(m_MixCtlsAdded * sizeof(stMixCtlProc), "NFSMixCtl Process Data Array", false);
    m_pSubChData_S = (stMixChSharedData *)Alloc(m_SharedSubMixCount * sizeof(stMixChSharedData), "SubMix Shared Data Block", false);
    m_pSubChData_U = (stMixChUniqueData *)Alloc(m_SubMixChannelsAdded * sizeof(stMixChUniqueData), "SubMix Unique Data Block", false);
    m_pSubChProc = (stSubMixChProc *)Alloc(m_SubMixChannelsAdded * sizeof(stSubMixChProc), "SubMix Proc Data Block", false);
    m_pMasterChData_S = (stMasterMixChSharedData *)Alloc(m_SharedMasterMixCount * sizeof(stMasterMixChSharedData),
                                                         "MasterMix Shared Data Block", false);
    m_pMasterChData_U = (stMasterMixChUniqueData *)Alloc(m_MasterChannelsAdded * sizeof(stMasterMixChUniqueData),
                                                         "MasterMix Unique Data Block", false);
    m_pMasterChProc = (stMasterMixChProc *)Alloc(m_MasterChannelsAdded * sizeof(stMasterMixChProc), "MasterMix Proc Data Block", false);
    m_p3DMixCtlData_S = (st3DMixCtlSharedData *)Alloc(m_Shared3DMixCtlCount * sizeof(st3DMixCtlSharedData),
                                                      "3DMixCtl Shared Data Block", false);
    m_p3DMixCtlData_U = (st3DMixCtlUniqueData *)Alloc(m_3DMixCtlsAdded * sizeof(st3DMixCtlUniqueData),
                                                      "3DMixCtl Unique Data Block", false);
    m_p3DMixCtlProc = (st3DMixCtlProc *)Alloc(m_3DMixCtlsAdded * sizeof(st3DMixCtlProc), "3DMixCtl Proc Data Block", false);
    m_pEvtMixCtlData_S = (stEvtMixCtlSharedData *)Alloc(m_SharedEvtMixCtlCount * sizeof(stEvtMixCtlSharedData),
                                                        "EvtMixCtl Shared Data Block", false);
    m_pEvtMixCtlData_U = (stEvtMixCtlUniqueData *)Alloc(m_EventCtlsAdded * sizeof(stEvtMixCtlUniqueData),
                                                        "EvtMixCtl Unique Data Block", false);
    m_pEvtMixCtlProc = (stEvtMixCtlProc *)Alloc(m_EventCtlsAdded * sizeof(stEvtMixCtlProc), "EvtMixCtl Proc Data Block", false);
}

/**
  \brief The next DMixIO input block, cleared.
  \param bincrement  Take the block (else only look at it).
  \return            The block.
*/
// 0x831C3918
int *NFSMixMap::GetNextInputBlock(bool bincrement)
{
    int *pblock = (int *)m_pDynMixInputBlocks + m_nAssignedInputBlocks * kInputsPerBlock;

    if (bincrement)
    {
        m_nAssignedInputBlocks++;
    }

    for (int n = 0; n < kInputsPerBlock; ++n)
    {
        pblock[n] = 0;
    }

    return pblock;
}

/**
  \brief The next free procedure, shared or per-copy data of an object kind (one function per block).
  \param bincrement  Take it (else only look at it).
  \return            The entry.
*/
// 0x831C3960
stEvtMixCtlProc *NFSMixMap::GetNextEvtMixCtlProc(bool bincrement)
{
    stEvtMixCtlProc *pproc = &m_pEvtMixCtlProc[m_nAssignedEvtMixCtlProc];

    if (bincrement)
    {
        m_nAssignedEvtMixCtlProc++;
    }

    return pproc;
}

// 0x831C3990
stEvtMixCtlSharedData *NFSMixMap::GetNextEvtMixCtlShared(bool bincrement)
{
    stEvtMixCtlSharedData *pdata = &m_pEvtMixCtlData_S[m_nAssignedEvtMixCtlShared];

    if (bincrement)
    {
        m_nAssignedEvtMixCtlShared++;
    }

    return pdata;
}

/// The per-copy data of an event mix control also starts the envelope off.
// 0x831C39C8
stEvtMixCtlUniqueData *NFSMixMap::GetNextEvtMixCtlUnique(bool bincrement)
{
    stEvtMixCtlUniqueData *pdata = &m_pEvtMixCtlData_U[m_nAssignedEvtMixCtlUnique];

    pdata->ClearAll();

    if (bincrement)
    {
        m_nAssignedEvtMixCtlUnique++;
    }

    return pdata;
}

// 0x831C3A20
st3DMixCtlProc *NFSMixMap::GetNext3DMixCtlProc(bool bincrement)
{
    st3DMixCtlProc *pproc = &m_p3DMixCtlProc[m_nAssigned3DMixCtlProc];

    if (bincrement)
    {
        m_nAssigned3DMixCtlProc++;
    }

    return pproc;
}

// 0x831C3A50
st3DMixCtlSharedData *NFSMixMap::GetNext3DMixCtlShared(bool bincrement)
{
    st3DMixCtlSharedData *pdata = &m_p3DMixCtlData_S[m_nAssigned3DMixCtlShared];

    if (bincrement)
    {
        m_nAssigned3DMixCtlShared++;
    }

    return pdata;
}

// 0x831C3A88
st3DMixCtlUniqueData *NFSMixMap::GetNext3DMixCtlUnique(bool bincrement)
{
    st3DMixCtlUniqueData *pdata = &m_p3DMixCtlData_U[m_nAssigned3DMixCtlUnique];

    if (bincrement)
    {
        m_nAssigned3DMixCtlUnique++;
    }

    return pdata;
}

// 0x831C3AB8
stMasterMixChProc *NFSMixMap::GetNextMasterMixProc(bool bincrement)
{
    stMasterMixChProc *pproc = &m_pMasterChProc[m_nAssignedMasterMixProc];

    if (bincrement)
    {
        m_nAssignedMasterMixProc++;
    }

    return pproc;
}

// 0x831C3AE8
stMasterMixChSharedData *NFSMixMap::GetNextMasterMixShared(bool bincrement)
{
    stMasterMixChSharedData *pdata = &m_pMasterChData_S[m_nAssignedMasterMixShared];

    if (bincrement)
    {
        m_nAssignedMasterMixShared++;
    }

    return pdata;
}

// 0x831C3B18
stMasterMixChUniqueData *NFSMixMap::GetNextMasterMixUnique(bool bincrement)
{
    stMasterMixChUniqueData *pdata = &m_pMasterChData_U[m_nAssignedMasterMixUnique];

    if (bincrement)
    {
        m_nAssignedMasterMixUnique++;
    }

    return pdata;
}

// 0x831C3B50
stSubMixChProc *NFSMixMap::GetNextSubMixProc(bool bincrement)
{
    stSubMixChProc *pproc = &m_pSubChProc[m_nAssignedSubMixProc];

    if (bincrement)
    {
        m_nAssignedSubMixProc++;
    }

    return pproc;
}

// 0x831C3B80
stMixChUniqueData *NFSMixMap::GetNextSubMixUnique(bool bincrement)
{
    stMixChUniqueData *pdata = &m_pSubChData_U[m_nAssignedSubMixUnique];

    if (bincrement)
    {
        m_nAssignedSubMixUnique++;
    }

    return pdata;
}

// 0x831C3BB0
stMixChSharedData *NFSMixMap::GetNextSubMixShared(bool bincrement)
{
    stMixChSharedData *pdata = &m_pSubChData_S[m_nAssignedSubMixShared];

    if (bincrement)
    {
        m_nAssignedSubMixShared++;
    }

    return pdata;
}

/// The next state copy of the block AllocateMixerMemory constructed.
// 0x831C3BE8
NFSMixMapState *NFSMixMap::GetNextMapState(bool bincrement)
{
    NFSMixMapState *pstate = (NFSMixMapState *)((char *)m_pStateProcMemBlock + m_CurrentStateProcBlockOffset);

    if (bincrement)
    {
        m_CurrentStateProcBlockOffset += sizeof(NFSMixMapState);
    }

    return pstate;
}

/**
  \brief The curve processor of a mix control's input: the existing one of the same input, else a new one at
         full scale. The curves of each shape are kept together (m_CurveProcsTotal[shape][0] slots each).
  \param pparams  The mix control's map data.
  \return         The curve, or NULL before the curves are allocated.
*/
// 0x831C3C10
stCurveDataProc *NFSMixMap::GetCurveDataPtr(stMixCtlParams *pparams)
{
    if (m_pCurveDataArray == NULL)
    {
        return NULL;
    }

    const int ncurvetype = (pparams->nINPUTID & MIXCTLIN_CURVETYPE_MASK) >> 24;
    int noffset = 0;

    for (int n = 0; n < ncurvetype; ++n)
    {
        noffset += m_CurveProcsTotal[n][0];
    }

    stCurveDataProc *pcdp = &m_pCurveDataArray[noffset];

    for (int n = 0; n < m_CurveProcsTotal[ncurvetype][1]; ++n, ++pcdp)
    {
        if (pcdp->nINPUTID == pparams->nINPUTID)
        {
            return pcdp;
        }
    }

    m_CurveProcsTotal[ncurvetype][1]++;
    pcdp->pInputParam = NULL;
    pcdp->dBOutput = 0;
    pcdp->Q15Output = kQ15FullScale;
    pcdp->nINPUTID = pparams->nINPUTID;
    return pcdp;
}

/**
  \brief Adds the scale input IDs of a mix control to the scale array (ConnectMixMap turns them into input
         pointers): an input of the control's own state is the same copy as the control, an input of another
         state is added once per copy of that state. The control's scale count becomes the number added.
  \param pmixctl   The mix control's map data (its scale IDs follow it).
  \param instance  The copy of the state.
  \return          The control's first scale, or NULL when it has none.
*/
// 0x831C3CE0
int *NFSMixMap::AddScaleIDs(stMixCtlParams *pmixctl, int instance)
{
    const int nscales = (pmixctl->nUScaleCntSwing >> 16) & 0x1F;

    if (nscales == 0)
    {
        return NULL;
    }

    int *pscaleids = (int *)(pmixctl + 1);
    int nadded = 0;
    int **pfirst = &m_pScalePtrArray[m_ScaleParamsIDCount];

    for (int n = 0; n < nscales; ++n)
    {
        const int scaleid = *pscaleids++;
        const int nscalestate = (scaleid >> kStateShift) & kStateMask;

        if (nscalestate != ((pmixctl->nINPUTID >> kStateShift) & kStateMask))
        {
            // Note: the copies are stored from the scale's own index on, so they overlap the next scale's.
            for (int ncopy = 0; ncopy < m_StateRefCount[nscalestate]; ++ncopy)
            {
                nadded++;
                m_pScalePtrArray[m_ScaleParamsIDCount + ncopy + n] = (int *)((ncopy << kObjIndexShift) | scaleid);
            }
        }
        else
        {
            nadded++;
            m_pScalePtrArray[m_ScaleParamsIDCount + n] = (int *)((instance << kObjIndexShift) | scaleid);
        }
    }

    pmixctl->nUScaleCntSwing = (nadded << 24) | (pmixctl->nUScaleCntSwing & 0xFFFFFF);
    m_ScaleParamsIDCount += nadded;
    return (int *)pfirst;
}

/**
  \brief AddScaleIDs for an event mix control (nothing while every scale is already added).
  \param pevtmixctl  The event's map data (its scale IDs follow it).
  \param instance    The copy of the state.
  \return            The event's first scale, or NULL when it has none.
*/
// 0x831C3DE0
int *NFSMixMap::AddScaleIDs(stMixEvtParams *pevtmixctl, int instance)
{
    if (m_ScaleParamsIDCount == m_ScaleParamsAdded)
    {
        return NULL;
    }

    const int nscales = (pevtmixctl->nUScaleCntSwing >> 16) & 0x1F;

    if (nscales == 0)
    {
        return NULL;
    }

    int *pscaleids = (int *)(pevtmixctl + 1);
    int nadded = 0;
    int **pfirst = &m_pScalePtrArray[m_ScaleParamsIDCount];

    for (int n = 0; n < nscales; ++n)
    {
        const int scaleid = *pscaleids++;
        const int nscalestate = (scaleid >> kStateShift) & kStateMask;

        if (nscalestate != ((pevtmixctl->nEVTCTLID >> kStateShift) & kStateMask))
        {
            for (int ncopy = 0; ncopy < m_StateRefCount[nscalestate]; ++ncopy)
            {
                m_pScalePtrArray[ncopy + n + m_ScaleParamsIDCount] = (int *)((ncopy << kObjIndexShift) | scaleid);
                nadded++;
            }
        }
        else
        {
            nadded++;
            m_pScalePtrArray[n + m_ScaleParamsIDCount] = (int *)((instance << kObjIndexShift) | scaleid);
        }
    }

    pevtmixctl->nUScaleCntSwing = (nadded << 24) | (pevtmixctl->nUScaleCntSwing & 0xFFFFFF);
    m_ScaleParamsIDCount += nadded;
    return (int *)pfirst;
}

// 0x831C3EF0
stMixCtlProc *NFSMixMap::GetProcessMixCtlPtr(bool bincrement)
{
    stMixCtlProc *pproc = &m_pMixCtlProc[m_nAssignedMixCtlProc];

    if (bincrement)
    {
        m_nAssignedMixCtlProc++;
    }

    return pproc;
}

/**
  \brief Gives a mix control its shared and per-copy data. The first copy of a state takes new shared data;
         later copies use the shared data of the same control (the last one whose object ID matches).
  \param pmixctl      The control's procedure.
  \param pparms       The control's map data.
  \param nstateindex  The copy of the state.
  \param ctlcount     The control's index in the state.
*/
// 0x831C3F20
void NFSMixMap::AssignMixCtlDataPtrs(stMixCtlProc *pmixctl, stMixCtlParams *pparms, int nstateindex, int ctlcount)
{
    if (nstateindex == 0)
    {
        pmixctl->psdata = &m_pMixCtlData_S[m_AssignedMixCtlsShared++];
    }
    else
    {
        // Object ID of the control: object type (bits 13-15), map type (bits 8-11), state and curve fields of the
        // input ID, and the control's index.
        const int objid = ((pparms->nINPUTID >> 16) & 0xE000) | (m_MapType << 8) | (pparms->nINPUTID & 0xFFF0000) | ctlcount;

        for (int n = 0; n < m_AssignedMixCtlsShared; ++n)
        {
            if (m_pMixCtlData_S[n].MIXCTLOBJID == objid)
            {
                pmixctl->psdata = &m_pMixCtlData_S[n];
            }
        }
    }

    pmixctl->pudata = &m_pMixCtlData_U[m_AssignedMixCtlsUnique++];
}

/**
  \brief Takes the output arrays of a number of channels (16 outputs each).
  \param nNumChannels  Number of channels.
  \return              The first array.
*/
// 0x831C3FE0
int *NFSMixMap::GetMasterChannelOutputArrayPtr(int nNumChannels)
{
    int *poutputs = &m_pMasterChannelOutputArrayBlock[m_CurrentMasterOutputBlockOffset];
    m_CurrentMasterOutputBlockOffset += nNumChannels * kInputsPerBlock;
    return poutputs;
}

/**
  \brief Takes a master channel's input list.
  \param nsize  Number of inputs.
  \return       The list.
*/
// 0x831C4008
int *NFSMixMap::GetMasterChannelInputPtr(int nsize)
{
    int *pinputs = &m_pMasterChannelInputs[m_CurrentMasterInputBlockOffset];
    m_CurrentMasterInputBlockOffset += nsize;
    return pinputs;
}

/**
  \brief Takes a sub channel's input list.
  \param nsize  Number of inputs.
  \return       The list.
*/
// 0x831C4028
int *NFSMixMap::GetSubChannelInputPtr(int nsize)
{
    int *pinputs = &m_pSubChannelInputs[m_CurrentSubInputBlockOffset];
    m_CurrentSubInputBlockOffset += nsize;
    return pinputs;
}

/**
  \brief The number of copies of a state.
  \param nstate  The state.
  \return        Its copies, 0 for a state the map does not have.
*/
// 0x831C4048
int NFSMixMap::GetMapStateCopies(int nstate)
{
    if (nstate < m_pMMHdr->NumStates)
    {
        return m_StateRefCount[nstate];
    }

    return 0;
}

/**
  \brief Sets the number of copies of a state.
  \param nstate  The state.
  \param ncopies Its copies.
*/
// 0x831C4070
void NFSMixMap::SetupStateRefCountFromGame(int nstate, int ncopies)
{
    m_StateRefCount[nstate] = ncopies;
}

/**
  \brief Creates one copy of a state (the first call for a state also sets up its first instance) and its mix
         controls, 3D mix controls and event mix controls.
  \param estate     The state.
  \param numstates  Number of copies of the state.
  \param objnum     The copy.
*/
// 0x831C4080
void NFSMixMap::CreateMainMapState(int estate, int numstates, int objnum)
{
    if (m_pStateProcs[estate] == NULL)
    {
        m_pStateProcs[estate] = GetNextMapState(true);
        m_pStateProcs[estate]->Initialize(this, estate, numstates, objnum);
    }

    m_pStateProcs[estate]->AddMixState(objnum, m_pStateProcs[estate]);

    int *pstateoffsets = (int *)((char *)m_pMMHdr + m_pMMHdr->StateTableOffset);
    stMixMapStateHdr *psmhdr = (stMixMapStateHdr *)((char *)m_pMMHdr + pstateoffsets[estate]);
    NFSMixMapState *pstate = m_pStateProcs[estate]->GetMixMapProc(objnum);

    pstate->SetStateHdr(psmhdr);
    pstate->CreateMixCtls();
    pstate->Create3DMixCtls();
    pstate->CreateEvtMixCtls();
}

/**
  \brief Counts the DMixIO objects the map needs (one per unique SFX, SFX control or 3D input ID among the
         master channel outputs, curve inputs, scale inputs, 3D inputs and event triggers), then allocates and
         constructs them, all unassigned.
*/
// 0x831C76B8
void NFSMixMap::AllocateDMixIOArrays()
{
    int nsfxobjs = 0;
    int nsfxctls = 0;
    int n3dobjs = 0;

    for (int nch = 0; nch < m_MasterChannelsAdded; ++nch)
    {
        const int id = m_pMasterChProc[nch].pMixChData_U->outputID;
        const unsigned int type = id & DMIXIO_ID_MASK & MIX_OBJ_TYPE_MASK;
        bool bunique = true;

        for (int n = 0; n < nch; ++n)
        {
            if ((m_pMasterChProc[n].pMixChData_U->outputID & DMIXIO_ID_MASK) == (id & DMIXIO_ID_MASK))
            {
                bunique = false;
                break;
            }
        }

        if (bunique)
        {
            if (dmxdbgprintctl & Nicotine::DMX_DBG_DMIXIO_PARSE)
            {
                mpMixerInterface->DMixPrintf("Unique Master: %d, ID: 0x%x \n", nsfxobjs, id);
            }

            switch (type)
            {
                case MIX_OBJ_TYPE_SFX:
                    nsfxobjs++;
                    break;
                case MIX_OBJ_TYPE_SFXCTL:
                    nsfxctls++;
                    break;
                case MIX_OBJ_TYPE_3DMIXCTL:
                    n3dobjs++;
                    break;
            }
        }
    }

    for (int ncurve = 0; ncurve < m_CurveProcsAdded; ++ncurve)
    {
        const int id = m_pCurveDataArray[ncurve].nINPUTID;
        const unsigned int dmixid = id & DMIXIO_ID_MASK;
        const unsigned int type = dmixid & MIX_OBJ_TYPE_MASK;
        bool bunique = true;

        if (type == MIX_OBJ_TYPE_SFX || type == MIX_OBJ_TYPE_SFXCTL || type == MIX_OBJ_TYPE_3DMIXCTL)
        {
            for (int n = 0; n < ncurve; ++n)
            {
                if ((m_pCurveDataArray[n].nINPUTID & DMIXIO_ID_MASK) == dmixid)
                {
                    bunique = false;
                    break;
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_MasterChannelsAdded; ++n)
                {
                    if ((m_pMasterChProc[n].pMixChData_U->outputID & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                        break;
                    }
                }
            }

            if (bunique)
            {
                switch (type)
                {
                    case MIX_OBJ_TYPE_SFX:
                        nsfxobjs++;
                        break;
                    case MIX_OBJ_TYPE_SFXCTL:
                        nsfxctls++;
                        break;
                    case MIX_OBJ_TYPE_3DMIXCTL:
                        n3dobjs++;
                        break;
                }

                int nindex = nsfxobjs - 1;

                if (type == MIX_OBJ_TYPE_SFXCTL)
                {
                    nindex = nsfxctls - 1;
                }

                if (dmxdbgprintctl & Nicotine::DMX_DBG_DMIXIO_PARSE)
                {
                    mpMixerInterface->DMixPrintf("Unique CurveProc: %d, ID: 0x%x \n", nindex, id);
                }
            }
        }
    }

    for (int nscale = 0; nscale < m_ScaleParamsAdded; ++nscale)
    {
        const int id = (int)m_pScalePtrArray[nscale];
        const unsigned int dmixid = id & DMIXIO_ID_MASK;
        const unsigned int type = dmixid & MIX_OBJ_TYPE_MASK;
        bool bunique = true;

        if (type == MIX_OBJ_TYPE_SFX || type == MIX_OBJ_TYPE_SFXCTL || type == MIX_OBJ_TYPE_3DMIXCTL)
        {
            for (int n = 0; n < nscale; ++n)
            {
                if (dmixid == ((int)m_pScalePtrArray[n] & DMIXIO_ID_MASK))
                {
                    bunique = false;
                    break;
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_MasterChannelsAdded; ++n)
                {
                    if ((m_pMasterChProc[n].pMixChData_U->outputID & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                        break;
                    }
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_CurveProcsAdded; ++n)
                {
                    if ((m_pCurveDataArray[n].nINPUTID & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                        break;
                    }
                }
            }
        }

        if (bunique)
        {
            if (type == MIX_OBJ_TYPE_SFX)
            {
                nsfxobjs++;
            }
            else if (type == MIX_OBJ_TYPE_SFXCTL)
            {
                nsfxctls++;
            }
            else if (type == MIX_OBJ_TYPE_3DMIXCTL)
            {
                n3dobjs++;
            }
            else
            {
                continue;
            }

            const char *ptypename = "SFXOBJ";
            int nindex = nsfxobjs - 1;

            if (type == MIX_OBJ_TYPE_SFXCTL)
            {
                ptypename = "SFXCTL";
                nindex = nsfxctls - 1;
            }
            else if (type == MIX_OBJ_TYPE_3DMIXCTL)
            {
                ptypename = "SFXCTL";
                nindex = n3dobjs - 1;
            }

            if (dmxdbgprintctl & Nicotine::DMX_DBG_DMIXIO_PARSE)
            {
                mpMixerInterface->DMixPrintf("Unique Scale ID : %d, ID: 0x%x type: %s\n", nindex, id, ptypename);
            }
        }
    }

    for (int n3d = 0; n3d < m_3DMixCtlsAdded; ++n3d)
    {
        const int id = m_p3DMixCtlProc[n3d].p3DMixCtlData_U->nINPUTID;
        const unsigned int dmixid = id & DMIXIO_ID_MASK;
        bool bunique = true;

        for (int n = 0; n < n3d; ++n)
        {
            if (dmixid == (m_p3DMixCtlProc[n].p3DMixCtlData_U->nINPUTID & DMIXIO_ID_MASK))
            {
                bunique = false;
                break;
            }
        }

        if (bunique)
        {
            for (int n = 0; n < m_MasterChannelsAdded; ++n)
            {
                if ((m_pMasterChProc[n].pMixChData_U->outputID & DMIXIO_ID_MASK) == dmixid)
                {
                    bunique = false;
                    break;
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_CurveProcsAdded; ++n)
                {
                    if ((m_pCurveDataArray[n].nINPUTID & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                        break;
                    }
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_ScaleParamsAdded; ++n)
                {
                    if (((int)m_pScalePtrArray[n] & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                        break;
                    }
                }
            }
        }

        if (bunique)
        {
            if (dmxdbgprintctl & Nicotine::DMX_DBG_DMIXIO_PARSE)
            {
                mpMixerInterface->DMixPrintf("Unique 3D ID : %d, ID: 0x%x \n", n3dobjs, id);
            }

            n3dobjs++;
        }
    }

    for (int nevt = 0; nevt < m_EventCtlsAdded; ++nevt)
    {
        const int id = (int)m_pEvtMixCtlProc[nevt].pData_U->pTriggerPtr;
        const unsigned int dmixid = id & DMIXIO_ID_MASK;
        const unsigned int type = dmixid & MIX_OBJ_TYPE_MASK;
        bool bunique = true;

        if (type == MIX_OBJ_TYPE_SFX || type == MIX_OBJ_TYPE_SFXCTL || type == MIX_OBJ_TYPE_3DMIXCTL)
        {
            for (int n = 0; n < nevt; ++n)
            {
                if (((int)m_pEvtMixCtlProc[n].pData_U->pTriggerPtr & DMIXIO_ID_MASK) == dmixid)
                {
                    bunique = false;
                    break;
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_MasterChannelsAdded; ++n)
                {
                    if ((m_pMasterChProc[n].pMixChData_U->outputID & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                        break;
                    }
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_CurveProcsAdded; ++n)
                {
                    if ((m_pCurveDataArray[n].nINPUTID & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                        break;
                    }
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_ScaleParamsAdded; ++n)
                {
                    if (((int)m_pScalePtrArray[n] & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                        break;
                    }
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_3DMixCtlsAdded; ++n)
                {
                    if (dmixid == (m_p3DMixCtlProc[n].p3DMixCtlData_U->nINPUTID & DMIXIO_ID_MASK))
                    {
                        bunique = false;
                        break;
                    }
                }
            }

            if (bunique)
            {
                switch (type)
                {
                    case MIX_OBJ_TYPE_SFX:
                        nsfxobjs++;
                        break;
                    case MIX_OBJ_TYPE_SFXCTL:
                        nsfxctls++;
                        break;
                    case MIX_OBJ_TYPE_3DMIXCTL:
                        n3dobjs++;
                        break;
                }

                int nindex = nsfxobjs - 1;

                if (type == MIX_OBJ_TYPE_SFXCTL)
                {
                    nindex = nsfxctls - 1;
                }
                else if (type == MIX_OBJ_TYPE_3DMIXCTL)
                {
                    nindex = n3dobjs - 1;
                }

                if (dmxdbgprintctl & Nicotine::DMX_DBG_DMIXIO_PARSE)
                {
                    mpMixerInterface->DMixPrintf("Unique Event ID : %d, ID: 0x%x \n", nindex, id);
                }
            }
        }
    }

    m_nTotalDMix3DIO = n3dobjs;
    m_nTotalDMixIO = n3dobjs + nsfxctls + nsfxobjs;

    if (dmxdbgprintctl & Nicotine::DMX_DBG_DMIXIO_PARSE)
    {
        mpMixerInterface->DMixPrintf("m_nTotalDMixIO : %d \n", m_nTotalDMixIO);
    }

    m_pDMixIOObj = (Nicotine::DMixIO **)Alloc(m_nTotalDMixIO * sizeof(Nicotine::DMixIO *), "DMixIO Ptr Array", false);
    m_pDMixIOMemBlock = (Nicotine::DMixIO **)Alloc(m_nTotalDMixIO * sizeof(Nicotine::DMixIO), "DMixIO Object Memory", false);

    for (int n = 0; n < m_nTotalDMixIO; ++n)
    {
        m_pDMixIOObj[n] = new ((char *)m_pDMixIOMemBlock + n * sizeof(Nicotine::DMixIO)) Nicotine::DMixIO;
        m_pDMixIOObj[n]->SetDMixID(-1);
    }
}

/**
  \brief Allocates the DMixIO input blocks: one per unique SFX, SFX control or 3D input of the curves, scales and
         3D mix controls, plus one per copy of each state for each unique event trigger.
*/
// 0x831C8090
void NFSMixMap::AllocateInputArrays()
{
    int ncurveinputs = 0;

    stCurveDataProc *pcurve = m_pCurveDataArray;

    for (int ncurve = 0; ncurve < m_CurveProcsAdded; ++ncurve, ++pcurve)
    {
        const int dmixid = pcurve->nINPUTID & DMIXIO_ID_MASK;
        const unsigned int ntype = dmixid & MIX_OBJ_TYPE_MASK;
        bool bunique = true;

        if ((ntype == MIX_OBJ_TYPE_SFXCTL) | (ntype == MIX_OBJ_TYPE_SFX) | (ntype == (unsigned int)MIX_OBJ_TYPE_3DMIXCTL))
        {
            for (int n = 0; n < ncurve; ++n)
            {
                if ((m_pCurveDataArray[n].nINPUTID & DMIXIO_ID_MASK) == dmixid)
                {
                    bunique = false;
                }
            }
        }
        else
        {
            bunique = false;
        }

        if (bunique)
        {
            ncurveinputs++;
        }
    }

    const int nscaleparams = m_ScaleParamsAdded;
    int nscaleinputs = 0;

    for (int nscale = 0; nscale < nscaleparams; ++nscale)
    {
        const unsigned int ntype = (int)m_pScalePtrArray[nscale] & MIX_OBJ_TYPE_MASK;
        bool bunique = true;

        if (ntype == MIX_OBJ_TYPE_SFX || ntype == MIX_OBJ_TYPE_SFXCTL || ntype == MIX_OBJ_TYPE_3DMIXCTL)
        {
            for (int n = 0; n < nscale; ++n)
            {
                if (((int)m_pScalePtrArray[nscale] & DMIXIO_ID_MASK) == ((int)m_pScalePtrArray[n] & DMIXIO_ID_MASK))
                {
                    bunique = false;
                }
            }
        }
        else
        {
            bunique = false;
        }

        if (bunique)
        {
            nscaleinputs++;
        }
    }

    int n3dinputs = 0;

    for (int n3d = 0; n3d < m_3DMixCtlsAdded; ++n3d)
    {
        const unsigned int dmixid = m_p3DMixCtlProc[n3d].p3DMixCtlData_U->nINPUTID & DMIXIO_ID_MASK;
        bool bunique = true;

        for (int n = 0; n < n3d; ++n)
        {
            if (dmixid == (m_p3DMixCtlProc[n].p3DMixCtlData_U->nINPUTID & DMIXIO_ID_MASK))
            {
                bunique = false;
            }
        }

        if (bunique)
        {
            for (int n = 0; n < nscaleparams; ++n)
            {
                if (((int)m_pScalePtrArray[n] & DMIXIO_ID_MASK) == dmixid)
                {
                    bunique = false;
                }
            }
        }

        if (bunique)
        {
            n3dinputs++;
        }
    }

    int nevtinputs = 0;

    for (int nstate = 0; nstate < m_pMMHdr->NumStates; ++nstate)
    {
        if (m_pStateProcs[nstate] == NULL)
        {
            continue;
        }

        const int nevts = m_pStateProcs[nstate]->GetNumEvtMixCtlsAdded();

        for (int nevt = 0; nevt < nevts; ++nevt)
        {
            bool bunique = true;
            const unsigned int dmixid =
                m_pStateProcs[nstate]->GetEvtMixCtlProc(nevt, 0)->pData_S->pMapParms->nTriggerID & DMIXIO_ID_MASK;

            for (int n = 0; n < nevt; ++n)
            {
                if ((m_pStateProcs[nstate]->GetEvtMixCtlProc(n, 0)->pData_S->pMapParms->nTriggerID & DMIXIO_ID_MASK) == dmixid)
                {
                    bunique = false;
                }
            }

            if (bunique)
            {
                for (int n = 0; n < m_ScaleParamsAdded; ++n)
                {
                    if (((int)m_pScalePtrArray[n] & DMIXIO_ID_MASK) == dmixid)
                    {
                        bunique = false;
                    }
                }

                if (bunique)
                {
                    // Compared without the mask, unlike the other lists.
                    for (int n = 0; n < m_3DMixCtlsAdded; ++n)
                    {
                        if ((unsigned int)m_p3DMixCtlProc[n].p3DMixCtlData_U->nINPUTID == dmixid)
                        {
                            bunique = false;
                        }
                    }
                }
            }

            if (bunique)
            {
                nevtinputs += m_pStateProcs[nstate]->GetStateRefCount();
            }
        }
    }

    m_pDynMixInputBlocks = (int **)Alloc((ncurveinputs + nscaleinputs + n3dinputs + nevtinputs) * kInputsPerBlock * sizeof(int),
                                         "DMIX SFXOBJ, SFXCTL Input Block", false);
}

/**
  \brief The value a mix object's input ID refers to: a mix control's curve (Q15) or dB output, a sub or master
         channel's output, a 3D mix control's rolloff (or its procedure), an event's output, or an input slot of
         the DMixIO of a SFX or SFX control (assigned and given an input block on first use).
  \param sfxid      The input ID.
  \param busedB     Take the dB output (else the Q15 one).
  \param bHACKINIT  For a 3D mix control, the procedure itself.
  \return           The value, or DUMMYINPUT for an ID of no known ntype.
*/
// 0x831C4148
int *NFSMixMap::GetObjectPtr(int sfxid, bool busedB, bool bHACKINIT)
{
    int *pvalue = &DUMMYINPUT;

    switch (sfxid & MIX_OBJ_TYPE_MASK)
    {
        case MIX_OBJ_TYPE_MIXCTL:
        {
            stMixCtlUniqueData *pudata = m_pStateProcs[(sfxid >> kStateShift) & kStateMask]->GetMixCtlProc(sfxid & MIXCTLIN_INDEX_MASK, (sfxid >> kObjIndexShift) & kObjIndexMask)->pudata;

            if (busedB)
            {
                return &pudata->CmpdBOut;
            }

            return &pudata->pstCurveData->Q15Output;
        }

        case MIX_OBJ_TYPE_MIXCH:
            if ((sfxid & MIXCHID_MIXCH_TYPE_MASK) == 0)
            {
                return &m_pStateProcs[(sfxid >> kStateShift) & kStateMask]->GetMasterMixChProc(sfxid & MIXCHIN_INDEX_MASK, (sfxid >> kObjIndexShift) & kObjIndexMask)->pMixChData_U->Output;
            }

            return &m_pStateProcs[(sfxid >> kStateShift) & kStateMask]->GetSubMixChProc(sfxid & MIXCHIN_INDEX_MASK, (sfxid >> kObjIndexShift) & kObjIndexMask)->pMixChData_U->Output;

        case MIX_OBJ_TYPE_SFX:
        case MIX_OBJ_TYPE_SFXCTL:
        {
            bool bfound = false;
            const unsigned int dmixid = sfxid & DMIXIO_ID_MASK;
            int n;

            for (n = 0; n < m_nAssignedDMixIOBlocks; ++n)
            {
                if (m_pDMixIOObj[n]->GetDMixID() == dmixid)
                {
                    bfound = true;
                    break;
                }
            }

            if (!bfound)
            {
                m_nAssignedDMixIOBlocks++;
                m_pDMixIOObj[n]->SetDMixInputPtr(GetNextInputBlock(true));
                m_pDMixIOObj[n]->SetDMixID(dmixid);
                mpMixerInterface->ConnectDMixIO(m_pDMixIOObj[n]);
            }

            // A DMixIO assigned by SETSFXID has an output block only.
            if (m_pDMixIOObj[n]->GetDMixInputPtr() == NULL)
            {
                m_pDMixIOObj[n]->SetDMixInputPtr(GetNextInputBlock(true));
            }

            return &m_pDMixIOObj[n]->GetDMixInputPtr()[sfxid & SFXIN_INPUT_MASK];
        }

        case MIX_OBJ_TYPE_3DMIXCTL:
        {
            if (bHACKINIT)
            {
                return (int *)m_pStateProcs[(sfxid >> kStateShift) & kStateMask]->Get3DMixCtlProc(sfxid & 0xFF, (sfxid >> kObjIndexShift) & kObjIndexMask);
            }

            st3DMixCtlUniqueData *pudata = m_pStateProcs[(sfxid >> kStateShift) & kStateMask]->Get3DMixCtlProc(sfxid & 0xFF, (sfxid >> kObjIndexShift) & kObjIndexMask)->p3DMixCtlData_U;

            if (busedB)
            {
                return &pudata->dBRolloff;
            }

            return &pudata->q15Rolloff;
        }

        case MIX_OBJ_TYPE_EVT:
        {
            stEvtMixCtlUniqueData *pudata = m_pStateProcs[(sfxid >> kStateShift) & kStateMask]->GetEvtMixCtlProc(sfxid & 0xFF, (sfxid >> kObjIndexShift) & kObjIndexMask)->pData_U;

            if (busedB)
            {
                return &pudata->output;
            }

            return &pudata->qoutput;
        }
    }

    return pvalue;
}

/**
  \brief A master channel of the map by its input ID.
  \param liSfxid  The channel's input ID.
  \return         The channel.
*/
// 0x831C4450
stMasterMixChProc *NFSMixMap::GetMasterMixChProc(int liSfxid)
{
    return m_pStateProcs[(liSfxid >> kStateShift) & kStateMask]->GetMasterMixChProc(liSfxid & MIXCHIN_INDEX_MASK,
                                                                                    (liSfxid >> kObjIndexShift) & kObjIndexMask);
}

/**
  \brief Connects the map: gives each master channel's sound object its output block (cleared, with the
         connected flag in its last slot), and turns the input IDs of curves, scales, 3D mix controls, events and
         channels into pointers to the values they read.
*/
// 0x831C4470
void NFSMixMap::ConnectMixMap()
{
    stMasterMixChProc *pMChP = m_pMasterChProc;

    for (int nch = 0; nch < m_MasterChannelsAdded; ++nch, ++pMChP)
    {
        stMasterMixChUniqueData *pMChD_U = pMChP->pMixChData_U;
        const bool bconnected = SETSFXID(pMChD_U->outputID, pMChD_U->pOutputs);
        int *poutputs = pMChD_U->pOutputs;

        for (int n = 0; n < kConnectedSlot; ++n)
        {
            poutputs[n] = 0;
        }

        poutputs[kConnectedSlot] = bconnected ? 1 : 0;
    }

    stCurveDataProc *pcdp = m_pCurveDataArray;

    for (int ncurve = 0; ncurve < m_CurveProcsAdded; ++ncurve, ++pcdp)
    {
        int *pinput = GetObjectPtr(pcdp->nINPUTID, false, false);

        pcdp->pInputParam = pinput;

        if (pinput == NULL)
        {
            pcdp->pInputParam = &DUMMYINPUT;
        }
    }

    for (int n = 0; n < m_ScaleParamsAdded; ++n)
    {
        m_pScalePtrArray[n] = GetObjectPtr((int)m_pScalePtrArray[n], false, false);
    }

    st3DMixCtlProc *p3DProc = m_p3DMixCtlProc;

    for (int n = 0; n < m_3DMixCtlsAdded; ++n, ++p3DProc)
    {
        p3DProc->p3DMixCtlData_U->pInputs = GetObjectPtr((int)p3DProc->p3DMixCtlData_U->pInputs, false, false);
    }

    stEvtMixCtlProc *pEVP = m_pEvtMixCtlProc;

    for (int n = 0; n < m_EventCtlsAdded; ++n, ++pEVP)
    {
        pEVP->pData_U->pTriggerPtr = GetObjectPtr((int)pEVP->pData_U->pTriggerPtr, false, false);
    }

    for (int n = 0; n < m_nTotalSubChannelInputs; ++n)
    {
        int *pinput = &m_pSubChannelInputs[n];
        *pinput = (int)GetObjectPtr(*pinput, true, false);
    }

    for (int n = 0; n < m_nTotalMasterChannelInputs; ++n)
    {
        int *pinput = &m_pMasterChannelInputs[n];
        *pinput = (int)GetObjectPtr(*pinput, true, true);
    }
}

/**
  \brief Fills the input lists of every sub and master channel of every state copy.
*/
// 0x831C46C0
void NFSMixMap::SetupStateProcArrays()
{
    for (int nstate = 0; nstate < m_pMMHdr->NumStates; ++nstate)
    {
        if (m_pStateProcs[nstate] == NULL)
        {
            continue;
        }

        for (int ncopy = 0; ncopy < m_pStateProcs[nstate]->m_ThisStateRefCnt; ++ncopy)
        {
            m_pStateProcs[nstate]->GetMixMapProc(ncopy)->InitializeSubChannels();
            m_pStateProcs[nstate]->GetMixMapProc(ncopy)->InitializeMasterChannels();
        }
    }
}

/**
  \brief Creates the copies of a state and fills their channel input lists.
  \param nstate   The state.
  \param ncopies  Number of copies.
*/
// 0x831C4768
void NFSMixMap::AddMapState(int nstate, int ncopies)
{
    m_StateRefCount[nstate] = 0;

    for (int ncopy = 0; ncopy < ncopies; ++ncopy)
    {
        CreateMainMapState(nstate, ncopies, ncopy);

        if (ncopy == 0)
        {
            m_pStateProcs[nstate]->m_NumStateCopies = ncopies;
        }
    }

    for (int ncopy = 0; ncopy < ncopies; ++ncopy)
    {
        m_pStateProcs[nstate]->GetMixMapProc(ncopy)->InitializeSubChannels();
        m_pStateProcs[nstate]->GetMixMapProc(ncopy)->InitializeMasterChannels();
    }
}

/**
  \brief The main map at the top of the chain of master maps.
*/
// 0x831C4820
NFSMixMap *NFSMixMap::GetMasterMixMap()
{
    NFSMixMap *pmap = this;

    while (pmap->m_pMasterMixMap)
    {
        if (!pmap->m_pMasterMixMap->GetMasterMixMap())
        {
            return pmap->m_pMasterMixMap;
        }

        pmap = pmap->m_pMasterMixMap;
    }

    return pmap;
}

/**
  \brief The map's master map, or the map itself when it is a main map.
*/
// 0x831C4890
NFSMixMap *NFSMixMap::GetSecondaryMap()
{
    if (m_pMasterMixMap)
    {
        return m_pMasterMixMap;
    }

    return this;
}

/**
  \brief Connects the map once every state copy exists: channel input lists, DMixIO objects, input pointers.
*/
// 0x831C8508
void NFSMixMap::InitMainMapStates()
{
    SetupStateProcArrays();
    AllocateDMixIOArrays();
    ConnectMixMap();
}

/**
  \brief Runs one frame of the map: the curves of every input, the mix controls (curve scaled by the control's
         ratio, plus its offset, times its scale inputs), then 3D mix controls, events and channels.
  \param dt        Frame time in seconds.
  \param camstate  The camera state.
*/
// 0x831C8548
void NFSMixMap::ProcessMixMap(float dt, int camstate)
{
    const int prevcamstate = m_CurCamState;
    stCurveDataProc *pcvdp = m_pCurveDataArray;

    m_fDeltaTimeRatio[1] = m_fDeltaTimeRatio[0];
    m_CurCamState = camstate;
    m_fDeltaTime = dt;
    m_fDeltaTimeRatio[0] = dt / F_DT_FRAME_LOCK;
    m_PrevCamState = prevcamstate;
    m_msDeltaTime = dt * 1000.0f;

    for (int ncurve = 0; ncurve < m_CurveProcsAdded; ++ncurve, ++pcvdp)
    {
        pcvdp->Q15Output = NFSMixShape::GetCurveOutput((eMIXTABLEID)((pcvdp->nINPUTID & MIXCTLIN_CURVETYPE_MASK) >> 24),
                                                        *pcvdp->pInputParam, false);
        pcvdp->dBOutput = NFSMixShape::GetdBFromQ15(pcvdp->Q15Output);
    }

    stMixCtlProc *pmxdp = m_pMixCtlProc;

    for (int nctl = 0; nctl < m_MixCtlsAdded; ++nctl, ++pmxdp)
    {
        stMixCtlSharedData *psdata = pmxdp->psdata;
        const int db = NFSMixShape::GetdBFromQ15(
            kQ15FullScale - (((kQ15FullScale - pmxdp->pudata->pstCurveData->Q15Output) * psdata->nRatio) >> 15)) + psdata->nOffset;
        stMixCtlUniqueData *pudata = pmxdp->pudata;
        int nscale = kQ15FullScale;

        if (pudata->ppScaleRatios)
        {
            const int nscales = (unsigned int)psdata->pstMixCtlParms->nUScaleCntSwing >> 24;

            for (int n = 0; n < nscales; ++n)
            {
                nscale = (*pudata->ppScaleRatios[n] * nscale) >> 15;
            }
        }

        pudata->CmpdBOut = (nscale * db) >> 15;
    }

    Update3DMixCtls();
    UpdateEvtMixCtls();
    UpdateSubChannels();
    UpdateMasterChannels();
    MixMasterChannels();
}

/**
  \brief Sums the inputs of every sub channel, clamped to the channel's swing (upper limit in the high half,
         lower limit as a negative in the low half).
*/
// 0x831C48A8
void NFSMixMap::UpdateSubChannels()
{
    stSubMixChProc *pSChP = m_pSubChProc;

    for (int nch = 0; nch < m_SubMixChannelsAdded; ++nch, ++pSChP)
    {
        stMixChUniqueData *pSChD_U = pSChP->pMixChData_U;
        stMixChSharedData *pSChD_S = pSChP->pMixChData_S;

        if (pSChD_U->pInputs == NULL)
        {
            continue;
        }

        const int ninputs = pSChD_S->NumInputs & 0xFF;
        pSChD_U->Output = 0;

        for (int n = 0; n < ninputs; ++n)
        {
            pSChD_U->Output += *(int *)pSChD_U->pInputs[n];
        }

        const int swing = pSChD_S->pMapParams->UpperLowerSwing;
        const int lower = swing | 0xFFFF0000;
        const int upper = (swing >> 16) & 0x7FFF;

        if (pSChD_U->Output > upper)
        {
            pSChD_U->Output = upper;
        }

        if (pSChD_U->Output < lower)
        {
            pSChD_U->Output = lower;
        }
    }
}

/**
  \brief Sums the inputs of every connected master channel onto its base level (the signed low half of its mix
         data); any silent input silences the channel. An unconnected channel is silent.
*/
// 0x831C4970
void NFSMixMap::UpdateMasterChannels()
{
    stMasterMixChProc *pMChP = m_pMasterChProc;

    for (int nch = 0; nch < m_MasterChannelsAdded; ++nch, ++pMChP)
    {
        stMasterMixChUniqueData *pMChD_U = pMChP->pMixChData_U;
        stMasterMixChSharedData *pMChD_S = pMChP->pMixChData_S;

        if (pMChD_U->pOutputs[kConnectedSlot] & kConnectedFlag)
        {
            // The channel's base level: the signed high half of its mix data.
            int base = (unsigned int)pMChD_S->pMapParams->MixData >> 16;
            pMChD_U->Output = base;

            if (base & 0x8000)
            {
                pMChD_U->Output = base | 0xFFFF0000;
            }

            if (pMChP->pMixChData_U->pInputs)
            {
                const int ninputs = pMChD_S->NumInputs & 0xFF;

                for (int n = 0; n < ninputs; ++n)
                {
                    const int input = *(int *)pMChD_U->pInputs[n];

                    if (input == kSilencedB)
                    {
                        n = ninputs;
                        pMChD_U->Output = kSilencedB;
                    }
                    else
                    {
                        pMChD_U->Output += input;
                    }
                }
            }
        }
        else
        {
            pMChD_U->Output = kSilencedB;
        }
    }
}

/**
  \brief Writes every master channel's presets into its sound object's outputs (16-bit values, two per int):
         volume and depth as Q15, pitch in cents, frequency in Hz, azimuth; a preset of a channel with 3D inputs
         adds the 3D input's rolloff or doppler, or takes its azimuth. An unconnected channel writes its first
         preset's rest value.
*/
// 0x831C4A58
void NFSMixMap::MixMasterChannels()
{
    stMasterMixChProc *pMChP = m_pMasterChProc;

    for (int nch = 0; nch < m_MasterChannelsAdded; ++nch, ++pMChP)
    {
        int *ppreset = pMChP->pMixChData_S->pPRESETS;
        int *poutputs = pMChP->pMixChData_U->pOutputs;
        const int npresets = ppreset[0] & 0x1F;
        const int presettype = (ppreset[0] >> 24) & 0xF;
        int *pdata = ppreset + 1;

        if (poutputs[kConnectedSlot] & kConnectedFlag)
        {
            for (int n = 0; n < npresets; ++n, ++pdata)
            {
                stMasterMixChUniqueData *pudata = pMChP->pMixChData_U;
                int *pchoutputs = pudata->pOutputs;
                // Each preset: output slot (bits 26-30), 3D input (bits 21-25), offset (low half).
                const int n3dinputs = (pMChP->pMixChData_S->NumInputs >> 16) & 0x1F;
                const int nslot = (*pdata >> 26) & 0x1F;
                const int n3dinput = (*pdata >> 21) & 0x1F;
                // Two 16-bit outputs per int: an odd slot is the high half.
                const int nword = nslot >> 1;
                const int nshift = (nslot & 1) * 16;
                const short offset = (short)*pdata;
                const int keepmask = 0xFFFF << (((nslot - 1) & 1) * 16);
                int value;

                if (n3dinputs > 0 && n3dinput < n3dinputs)
                {
                    st3DMixCtlProc *p3d = pudata->p3DData[n3dinput];

                    // Bit 31: the preset takes the 3D input's azimuth.
                    if (*pdata & 0x80000000)
                    {
                        value = (unsigned short)p3d->p3DMixCtlData_U->azimuth;
                    }
                    else
                    {
                        switch (presettype)
                        {
                            case Nicotine::DMixIO::DMX_VOL:
                            case Nicotine::DMixIO::DMX_DEPTH:
                                value = p3d->p3DMixCtlData_U->dBRolloff + pudata->Output + offset;

                                if (value < kSilencedB)
                                {
                                    value = NFSMixShape::GetQ15FromHundredthsdB(kSilencedB);
                                }
                                else
                                {
                                    if (value > 0)
                                    {
                                        value = 0;
                                    }

                                    value = NFSMixShape::GetQ15FromHundredthsdB(value);
                                }
                                break;

                            case Nicotine::DMixIO::DMX_PITCH:
                                value = p3d->p3DMixCtlData_U->DopplerCents + pudata->Output + offset;

                                if (value > 2400)
                                {
                                    value = 2400;
                                }
                                else if (value < -4800)
                                {
                                    value = 0;
                                }
                                break;

                            case Nicotine::DMixIO::DMX_FREQ:
                                value = pudata->Output + offset;

                                if (value < kSilencedB)
                                {
                                    value = kSilencedB;
                                }
                                else if (value > 0)
                                {
                                    value = 0;
                                }
                                break;

                            default:
                                value = pudata->Output;
                                break;
                        }
                    }
                }
                else
                {
                    value = pudata->Output + offset;

                    switch (presettype)
                    {
                        case Nicotine::DMixIO::DMX_VOL:
                        case Nicotine::DMixIO::DMX_DEPTH:
                            if (value < kSilencedB)
                            {
                                value = NFSMixShape::GetQ15FromHundredthsdB(kSilencedB);
                            }
                            else
                            {
                                if (value > 0)
                                {
                                    value = 0;
                                }

                                value = NFSMixShape::GetQ15FromHundredthsdB(value);
                            }
                            break;

                        case Nicotine::DMixIO::DMX_PITCH:
                            if (value > 2400)
                            {
                                value = 2400;
                            }
                            else if (value < -4800)
                            {
                                value = -4800;
                            }
                            break;

                        case Nicotine::DMixIO::DMX_FREQ:
                            if (value < kSilencedB)
                            {
                                value = kSilencedB;
                            }
                            else if (value > 0)
                            {
                                value = 0;
                            }

                            // Hz of a 25 kHz sample shifted by value cents.
                            value = (int)(NFSMixShape::GetPitchMultFromCents(value) * 25000.0f);
                            break;

                        default:
                            if (value < 0)
                            {
                                value = 0;
                            }
                            else if (value > 25000)
                            {
                                value = 25000;
                            }
                            break;
                    }
                }

                pchoutputs[nword] = (pchoutputs[nword] & keepmask) | ((unsigned short)value << nshift);
            }
        }
        else
        {
            int value;

            switch (presettype)
            {
                case Nicotine::DMixIO::DMX_PITCH:
                    value = 0;
                    break;
                case Nicotine::DMixIO::DMX_FREQ:
                    value = 25000;
                    break;
                case Nicotine::DMixIO::DMX_VOL:
                    value = kSilencedB;
                    break;
                case Nicotine::DMixIO::DMX_DEPTH:
                    value = kSilencedB;
                    break;
                default:
                    value = kSilencedB;
                    break;
            }

            const int nslot = (*pdata >> 26) & 0x1F;
            poutputs[nslot >> 1] = (poutputs[nslot >> 1] & (0xFFFF << (((nslot - 1) & 1) * 16))) |
                                   ((unsigned short)value << ((nslot & 1) * 16));
        }
    }
}

/**
  \brief Runs the envelopes of the event mix controls: an off event without a trigger stays cleared (silent if
         it is an all-pass control); otherwise the envelope advances and its Q15 output becomes the dB output,
         scaled by the event's ratio and offset (or taken as is for an all-pass control) and its scale inputs.
*/
// 0x831C64F0
void NFSMixMap::UpdateEvtMixCtls()
{
    stEvtMixCtlProc *pevtproc = m_pEvtMixCtlProc;

    for (int nevt = 0; nevt < m_EventCtlsAdded; ++nevt, ++pevtproc)
    {
        stEvtMixCtlUniqueData *pevt_U = pevtproc->pData_U;
        stEvtMixCtlSharedData *pevt_S = pevtproc->pData_S;

        if (pevt_U->eCurrentStage == eEnvelopeStage_Off && *pevt_U->pTriggerPtr == 0)
        {
            pevt_U->ClearAll();

            if ((pevt_S->pMapParms->nEVTCTLID >> 9) & 1)
            {
                pevt_U->output = kSilencedB;
            }

            continue;
        }

        pevt_U->msStageElapsed += m_msDeltaTime;

        switch ((pevtproc->pData_S->pMapParms->nEVTCTLID >> 24) & 0xF)
        {
            case DMENV_AR:
                UpdateAREvent(pevtproc);
                break;
            case DMENV_ASR:
                UpdateASREvent(pevtproc);
                break;
            case DMENV_ADSR:
                UpdateADSREvent(pevtproc);
                break;
            case DMENV_LFO:
                UpdateLFOEvent(pevtproc);
                break;
        }

        int nswing = pevt_S->pMapParms->nUScaleCntSwing & 0xFFFF;

        if (nswing & 0x8000)
        {
            nswing |= 0xFFFF0000;
        }

        // EVTID_ALLPASS_CONTROL
        const bool ballpass = ((pevt_S->pMapParms->nEVTCTLID >> 9) & 1) != 0;

        if (ballpass)
        {
            pevt_U->output = NFSMixShape::GetdBFromQ15(pevt_U->qoutput);
        }
        else if (nswing > 0)
        {
            pevt_U->output =
                NFSMixShape::GetdBFromQ15(((pevt_U->qoutput * pevt_S->nRatio) >> 15) - pevt_S->nRatio + kQ15FullScale) + pevt_S->nOffset;
        }
        else
        {
            pevt_U->output = NFSMixShape::GetdBFromQ15(kQ15FullScale - ((pevt_U->qoutput * pevt_S->nRatio) >> 15));
        }

        if (pevtproc->pData_U->ppScaleRatios)
        {
            int **ppscales = pevtproc->pData_U->ppScaleRatios;
            int nscale = kQ15FullScale;
            const int nscales = (unsigned int)pevtproc->pData_S->pMapParms->nUScaleCntSwing >> 24;

            for (int n = 0; n < nscales; ++n)
            {
                nscale = (*ppscales[n] * nscale) >> 15;
            }

            if (ballpass)
            {
                pevtproc->pData_U->output = NFSMixShape::GetdBFromQ15(
                    (NFSMixShape::GetQ15FromHundredthsdB(pevtproc->pData_U->output) * nscale) >> 15);
            }
            else
            {
                pevtproc->pData_U->output = (pevtproc->pData_U->output * nscale) >> 15;
            }
        }
    }
}

/**
  \brief LFO envelopes are not implemented.
*/
// 0x831C4DE0
void NFSMixMap::UpdateLFOEvent(stEvtMixCtlProc *pProc)
{
}

/**
  \brief Advances an attack-decay-sustain-release envelope. The event's parameters: attack time and shape
         (nParam_00), sustain time, decay shape and decay time (nParam_01, low and high halves), release time
         and shape and the sustain level (nParam_02). A triggered-finish event holds its sustain while the
         trigger is on and releases when it goes off; a retriggerable one restarts its attack from the release.
  \param pProc  The event.
*/
// 0x831C4DE8
void NFSMixMap::UpdateADSREvent(stEvtMixCtlProc *pProc)
{
    stMixEvtParams *pparms = pProc->pData_S->pMapParms;
    stEvtMixCtlUniqueData *pDataU = pProc->pData_U;
    const bool btrigger = *pDataU->pTriggerPtr != 0;
    const eMIXTABLEID eattackshape = (eMIXTABLEID)((pparms->nParam_00 >> 12) & 0xF);
    const int nattack = pparms->nParam_00 & 0xFFF;
    const eMIXTABLEID edecayshape = (eMIXTABLEID)((pparms->nParam_01 >> 12) & 0xF);
    const int nsustain = pparms->nParam_01 & 0xFFF;
    const int ndecay = (pparms->nParam_01 >> 16) & 0xFFF;
    const eMIXTABLEID ereleaseshape = (eMIXTABLEID)((pparms->nParam_02 >> 12) & 0xF);
    const int nrelease = pparms->nParam_02 & 0xFFF;
    const int qsustain = pparms->nParam_02 >> 16;
    const bool bretrigger = ((pparms->nEVTCTLID >> 10) & 1) != 0;   // EVTID_RETRIGGERABLE_CONTROL
    const bool bfinish = ((pparms->nEVTCTLID >> 8) & 1) != 0;       // EVTID_TRIGGERED_FINISH_MASK
    const float fattackms = (float)nattack * ENV_MS_PER_TICK;
    const float fsustainms = (float)nsustain * ENV_MS_PER_TICK;
    const float fdecayms = (float)ndecay * ENV_MS_PER_TICK;
    const float freleasems = (float)nrelease * ENV_MS_PER_TICK;

    for (;;)
    {
        switch (pDataU->eCurrentStage)
        {
            case eEnvelopeStage_Off:
                pDataU->eCurrentStage = eEnvelopeStage_Attack;
                // fall through

            case eEnvelopeStage_Attack:
                if (bfinish && !btrigger)
                {
                    // Released during the attack: start the release where the attack's level is.
                    pDataU->eCurrentStage = eEnvelopeStage_Release;

                    if (fattackms >= ENV_MIN_MS)
                    {
                        pDataU->qStart = pDataU->qoutput;
                        pDataU->msStageElapsed = pDataU->msStart = ((fattackms - pDataU->msStageElapsed) / fattackms) * freleasems;
                    }
                    else
                    {
                        pDataU->msStart = freleasems;
                        pDataU->msStageElapsed = freleasems;
                        pDataU->qStart = pDataU->qoutput;
                    }
                    break;
                }

                if (pDataU->msStageElapsed >= fattackms)
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->eCurrentStage = eEnvelopeStage_Decay;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = kQ15FullScale;
                    break;
                }

                if (fattackms > ENV_MIN_MS)
                {
                    float t = pDataU->msStageElapsed - pDataU->msStart;

                    if (fattackms - pDataU->msStart > 0.0f)
                    {
                        t = t / (fattackms - pDataU->msStart);
                    }

                    const int qstart = pDataU->qStart;
                    pDataU->qoutput = (int)(NFSMixShape::GetFloatCurveOutput(eattackshape, t) * (float)(kQ15FullScale - qstart)) + qstart;
                }
                else
                {
                    pDataU->qoutput = kQ15FullScale;
                }
                return;

            case eEnvelopeStage_Decay:
                if (!btrigger & bfinish)
                {
                    pDataU->eCurrentStage = eEnvelopeStage_Release;
                    pDataU->qStart = pDataU->qoutput;
                    pDataU->msStageElapsed = pDataU->msStart = ((fdecayms - pDataU->msStageElapsed) / fdecayms) * freleasems;
                    break;
                }

                if ((!bfinish || btrigger) && pDataU->msStageElapsed > fdecayms)
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->eCurrentStage = eEnvelopeStage_Sustain;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = qsustain;
                    break;
                }
                else
                {
                    float t = pDataU->msStageElapsed - pDataU->msStart;

                    if (fdecayms - pDataU->msStart > 0.0f)
                    {
                        t = t / (fdecayms - pDataU->msStart);
                    }

                    const int qstart = pDataU->qStart;
                    pDataU->qoutput =
                        (int)((1.0f - NFSMixShape::GetFloatCurveOutput(edecayshape, 1.0f - t)) * (float)(qsustain - qstart)) + qstart;
                }
                return;

            case eEnvelopeStage_Sustain:
                if ((!btrigger & bfinish) || (!bfinish && pDataU->msStageElapsed > fsustainms))
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->eCurrentStage = eEnvelopeStage_Release;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = qsustain;
                    break;
                }

                pDataU->qoutput = qsustain;

                // A triggered-finish event holds its sustain for as long as the trigger is on.
                if (bfinish)
                {
                    pDataU->msStageElapsed = 0.0f;
                }
                return;

            default:
                if (pDataU->msStageElapsed >= freleasems)
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = 0;
                    pDataU->eCurrentStage = eEnvelopeStage_Off;
                    pDataU->output = 0;
                    pDataU->qoutput = 0;
                    return;
                }

                if (btrigger && bretrigger)
                {
                    // Retriggered during the release: restart the attack from the release's level.
                    pDataU->eCurrentStage = eEnvelopeStage_Attack;

                    if (freleasems >= ENV_MIN_MS)
                    {
                        pDataU->qStart = pDataU->qoutput;
                        pDataU->msStageElapsed = pDataU->msStart = ((freleasems - pDataU->msStageElapsed) / freleasems) * fattackms;
                    }
                    else
                    {
                        pDataU->msStart = fattackms;
                        pDataU->msStageElapsed = fattackms;
                        pDataU->qStart = pDataU->qoutput;
                    }
                    break;
                }
                else
                {
                    float t = pDataU->msStageElapsed - pDataU->msStart;

                    if (freleasems - pDataU->msStart > 0.0f)
                    {
                        t = t / (freleasems - pDataU->msStart);
                    }

                    const int qstart = pDataU->qStart;
                    pDataU->qoutput = qstart - (int)((1.0f - NFSMixShape::GetFloatCurveOutput(ereleaseshape, 1.0f - t)) * (float)qstart);
                }
                return;
        }
    }
}

/**
  \brief Advances an attack-sustain-release envelope (full scale sustain). The event's parameters: attack time
         and shape (nParam_00), sustain time (nParam_01), release time and shape (nParam_02).
  \param pProc  The event.
*/
// 0x831C5270
void NFSMixMap::UpdateASREvent(stEvtMixCtlProc *pProc)
{
    stMixEvtParams *pparms = pProc->pData_S->pMapParms;
    stEvtMixCtlUniqueData *pDataU = pProc->pData_U;
    const bool btrigger = *pDataU->pTriggerPtr != 0;
    const eMIXTABLEID eattackshape = (eMIXTABLEID)((pparms->nParam_00 >> 12) & 0xF);
    const int nattack = pparms->nParam_00 & 0xFFF;
    const int nsustain = pparms->nParam_01 & 0xFFF;
    const eMIXTABLEID ereleaseshape = (eMIXTABLEID)((pparms->nParam_02 >> 12) & 0xF);
    const int nrelease = pparms->nParam_02 & 0xFFF;
    const bool bretrigger = ((pparms->nEVTCTLID >> 10) & 1) != 0;
    const bool bfinish = ((pparms->nEVTCTLID >> 8) & 1) != 0;
    const float fsustainms = (float)nsustain * ENV_MS_PER_TICK;
    const float fattackms = (float)nattack * ENV_MS_PER_TICK;
    const float freleasems = (float)nrelease * ENV_MS_PER_TICK;

    for (;;)
    {
        switch (pDataU->eCurrentStage)
        {
            case eEnvelopeStage_Off:
                pDataU->eCurrentStage = eEnvelopeStage_Attack;
                // fall through

            case eEnvelopeStage_Attack:
                if (bfinish && !btrigger)
                {
                    pDataU->eCurrentStage = eEnvelopeStage_Release;

                    if (fattackms >= ENV_MIN_MS)
                    {
                        pDataU->qStart = pDataU->qoutput;
                        pDataU->msStageElapsed = pDataU->msStart = ((fattackms - pDataU->msStageElapsed) / fattackms) * freleasems;
                    }
                    else
                    {
                        pDataU->msStart = freleasems;
                        pDataU->msStageElapsed = freleasems;
                        pDataU->qStart = pDataU->qoutput;
                    }
                    break;
                }

                if (pDataU->msStageElapsed >= fattackms)
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->eCurrentStage = eEnvelopeStage_Sustain;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = kQ15FullScale;
                    break;
                }

                if (fattackms == 0.0f)
                {
                    pDataU->qoutput = kQ15FullScale;
                }
                else
                {
                    float t = pDataU->msStageElapsed - pDataU->msStart;

                    if (fattackms - pDataU->msStart > 0.0f)
                    {
                        t = t / (fattackms - pDataU->msStart);
                    }

                    const int qstart = pDataU->qStart;
                    pDataU->qoutput = (int)(NFSMixShape::GetFloatCurveOutput(eattackshape, t) * (float)(kQ15FullScale - qstart)) + qstart;
                }
                return;

            case eEnvelopeStage_Sustain:
                if ((!btrigger & bfinish) || (!bfinish && pDataU->msStageElapsed > fsustainms))
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->eCurrentStage = eEnvelopeStage_Release;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = kQ15FullScale;
                    break;
                }

                pDataU->qoutput = kQ15FullScale;

                if (bfinish)
                {
                    pDataU->msStageElapsed = 0.0f;
                }
                return;

            default:
                if (pDataU->msStageElapsed >= freleasems)
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = 0;
                    pDataU->eCurrentStage = eEnvelopeStage_Off;
                    pDataU->output = 0;
                    pDataU->qoutput = 0;
                    return;
                }

                if (btrigger && bretrigger)
                {
                    pDataU->eCurrentStage = eEnvelopeStage_Attack;

                    if (freleasems >= ENV_MIN_MS)
                    {
                        pDataU->qStart = pDataU->qoutput;
                        pDataU->msStageElapsed = pDataU->msStart = ((freleasems - pDataU->msStageElapsed) / freleasems) * fattackms;
                    }
                    else
                    {
                        pDataU->msStart = fattackms;
                        pDataU->msStageElapsed = fattackms;
                        pDataU->qStart = pDataU->qoutput;
                    }
                    break;
                }
                else
                {
                    float t = pDataU->msStageElapsed - pDataU->msStart;

                    if (freleasems - pDataU->msStart > 0.0f)
                    {
                        t = t / (freleasems - pDataU->msStart);
                    }

                    const int qstart = pDataU->qStart;
                    pDataU->qoutput = qstart - (int)((1.0f - NFSMixShape::GetFloatCurveOutput(ereleaseshape, 1.0f - t)) * (float)qstart);
                }
                return;
        }
    }
}

/**
  \brief Advances an attack-release envelope: the attack runs to full scale, then the release starts. The
         event's parameters: attack time and shape (nParam_00), release time and shape (nParam_02).
  \param pProc  The event.
*/
// 0x831C55C8
void NFSMixMap::UpdateAREvent(stEvtMixCtlProc *pProc)
{
    stMixEvtParams *pparms = pProc->pData_S->pMapParms;
    stEvtMixCtlUniqueData *pDataU = pProc->pData_U;
    const bool btrigger = *pDataU->pTriggerPtr != 0;
    const eMIXTABLEID eattackshape = (eMIXTABLEID)((pparms->nParam_00 >> 12) & 0xF);
    const int nattack = pparms->nParam_00 & 0xFFF;
    const eMIXTABLEID ereleaseshape = (eMIXTABLEID)((pparms->nParam_02 >> 12) & 0xF);
    const int nrelease = pparms->nParam_02 & 0xFFF;
    const bool bretrigger = ((pparms->nEVTCTLID >> 10) & 1) != 0;
    const float fattackms = (float)nattack * ENV_MS_PER_TICK;
    const float freleasems = (float)nrelease * ENV_MS_PER_TICK;

    for (;;)
    {
        switch (pDataU->eCurrentStage)
        {
            case eEnvelopeStage_Off:
                pDataU->eCurrentStage = eEnvelopeStage_Attack;
                // fall through

            case eEnvelopeStage_Attack:
                if (pDataU->msStageElapsed >= fattackms)
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->eCurrentStage = eEnvelopeStage_Release;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = kQ15FullScale;
                    break;
                }

                if (fattackms == 0.0f)
                {
                    pDataU->qoutput = kQ15FullScale;
                }
                else
                {
                    float t = pDataU->msStageElapsed - pDataU->msStart;

                    if (fattackms - pDataU->msStart > 0.0f)
                    {
                        t = t / (fattackms - pDataU->msStart);
                    }

                    const int qstart = pDataU->qStart;
                    pDataU->qoutput = (int)(NFSMixShape::GetFloatCurveOutput(eattackshape, t) * (float)(kQ15FullScale - qstart)) + qstart;
                }
                return;

            default:
                if (pDataU->msStageElapsed >= freleasems)
                {
                    pDataU->msStageElapsed = 0.0f;
                    pDataU->msStart = 0.0f;
                    pDataU->qStart = 0;
                    pDataU->eCurrentStage = eEnvelopeStage_Off;
                    pDataU->output = 0;
                    pDataU->qoutput = 0;
                    return;
                }

                if (btrigger && bretrigger)
                {
                    pDataU->eCurrentStage = eEnvelopeStage_Attack;

                    if (freleasems >= ENV_MIN_MS)
                    {
                        pDataU->qStart = pDataU->qoutput;
                        pDataU->msStageElapsed = pDataU->msStart = ((freleasems - pDataU->msStageElapsed) / freleasems) * fattackms;
                    }
                    else
                    {
                        pDataU->msStart = fattackms;
                        pDataU->msStageElapsed = fattackms;
                        pDataU->qStart = pDataU->qoutput;
                    }
                    break;
                }
                else
                {
                    float t = pDataU->msStageElapsed - pDataU->msStart;

                    if (freleasems - pDataU->msStart > 0.0f)
                    {
                        t = t / (freleasems - pDataU->msStart);
                    }

                    const int qstart = pDataU->qStart;
                    pDataU->qoutput = qstart - (int)(NFSMixShape::GetFloatCurveOutput(ereleaseshape, 1.0f - t) * (float)qstart);
                }
                return;
        }
    }
}

/**
  \brief Updates the 3D mix controls. On a camera state change each control takes the parameters of the new
         state (of state 0 if it has none for it). Then for each connected control: the distance (to the camera
         or the player) and azimuth pick the quadrant's two distance ranges and curve shapes for the rolloff,
         and the velocity input gives a smoothed doppler shift.
*/
// 0x831C5818
void NFSMixMap::Update3DMixCtls()
{
    if (m_CurCamState != m_PrevCamState)
    {
        st3DMixCtlSharedData *p3Ds = m_p3DMixCtlData_S;

        for (int n = 0; n < m_nAssigned3DMixCtlShared; ++n, ++p3Ds)
        {
            bool bfound = false;
            int ncamstate = m_CurCamState;
            st3DStateParams *pcamstates = &p3Ds->pMapParams->StateParams;
            const int ncamstates = (p3Ds->pMapParams->nINPUTID & MIXCTLIN_CURVETYPE_MASK) >> 24;

            for (;;)
            {
                st3DStateParams *pcam = pcamstates;

                for (int ncam = 0; ncam < ncamstates; ++ncam, ++pcam)
                {
                    if (((pcam->n3DSTATEINFOID >> 24) & 0xF) == ncamstate)
                    {
                        p3Ds->pCurStateParams = pcam;
                        bfound = true;
                        p3Ds->PrevCamState = m_PrevCamState;
                        p3Ds->msSinceCamTrans = 0;
                        p3Ds->CurCamState = m_CurCamState;
                        break;
                    }
                }

                if (bfound)
                {
                    break;
                }

                // No parameters for this camera state: use the default state's.
                ncamstate = 0;
            }
        }
    }

    st3DMixCtlProc *p3Dproc = m_p3DMixCtlProc;

    for (int n = 0; n < m_3DMixCtlsAdded; ++n, ++p3Dproc)
    {
        if (p3Dproc->p3DMixCtlData_U->pInputs[kConnectedSlot] & kConnectedFlag)
        {
            st3DStateParams *pstate = p3Dproc->p3DMixCtlData_S->pCurStateParams;
            const int curves = pstate->nCURVEID_DOPPLER;
            const int disttype = (pstate->n3DSTATEINFOID >> 12) & 0xF;
            const int azimtype = (pstate->n3DSTATEINFOID >> 8) & 0xF;
            st3DMixCtlUniqueData *pudata = p3Dproc->p3DMixCtlData_U;
            int qDist[2];
            eMIXTABLEID eshape1 = SHAPE_DWN_LINEAR;
            eMIXTABLEID eshape2 = SHAPE_DWN_LINEAR;
            int nrelazimuth = 0;
            float fmin1 = 0.0f;
            float fmax1 = 0.0f;
            float fmin2 = 0.0f;
            float fmax2 = 0.0f;
            float fdist1;

            // Distances are in hundredths.
            switch (disttype)
            {
                case 0:
                    fdist1 = (float)pudata->pInputs[Nicotine::DMix3DIO::DIST_TO_CAMERA] * 0.01f;
                    break;
                case 1:
                    fdist1 = (float)pudata->pInputs[Nicotine::DMix3DIO::DIST_TO_PLAYER] * 0.01f;
                    break;
                default:
                    fdist1 = -1.0f;
                    break;
            }

            float fdist2 = fdist1;
            int azimuth;

            switch (azimtype)
            {
                case 0:
                    azimuth = pudata->pInputs[Nicotine::DMix3DIO::AZIM_TO_CAMERA];
                    break;
                case 1:
                    azimuth = pudata->pInputs[Nicotine::DMix3DIO::AZIM_TO_PLAYER];
                    break;
                default:
                    azimuth = 0;
                    break;
            }

            pudata->azimuth = azimuth;

            // The azimuth's quadrant (0x4000 each) picks the distance ranges (max in the high half, min in the low
            // half) and curve shapes of its two edges.
            switch ((azimuth >> 14) & 3)
            {
                case 0:
                    nrelazimuth = azimuth;
                    fmin1 = (float)(pstate->nQ0MinMax & 0x7FFF);
                    fmax1 = (float)((pstate->nQ0MinMax >> 16) & 0x7FFF);
                    fmin2 = (float)(pstate->nQ1MinMax & 0x7FFF);
                    fmax2 = (float)((pstate->nQ1MinMax >> 16) & 0x7FFF);
                    eshape1 = (eMIXTABLEID)((curves >> 28) & 0xF);
                    eshape2 = (eMIXTABLEID)((curves >> 16) & 0xF);
                    break;
                case 1:
                    nrelazimuth = azimuth - 0x4000;
                    fmin1 = (float)(pstate->nQ1MinMax & 0x7FFF);
                    fmax1 = (float)((pstate->nQ1MinMax >> 16) & 0x7FFF);
                    fmin2 = (float)(pstate->nQ2MinMax & 0x7FFF);
                    fmax2 = (float)((pstate->nQ2MinMax >> 16) & 0x7FFF);
                    eshape1 = (eMIXTABLEID)((curves >> 16) & 0xF);
                    eshape2 = (eMIXTABLEID)((curves >> 24) & 0xF);
                    break;
                case 2:
                    nrelazimuth = azimuth - 0x8000;
                    fmin1 = (float)(pstate->nQ2MinMax & 0x7FFF);
                    fmax1 = (float)((pstate->nQ2MinMax >> 16) & 0x7FFF);
                    fmin2 = (float)(pstate->nQ3MinMax & 0x7FFF);
                    fmax2 = (float)((pstate->nQ3MinMax >> 16) & 0x7FFF);
                    eshape1 = (eMIXTABLEID)((curves >> 24) & 0xF);
                    eshape2 = (eMIXTABLEID)((curves >> 20) & 0xF);
                    break;
                case 3:
                    nrelazimuth = azimuth - 0xC000;
                    fmin1 = (float)(pstate->nQ3MinMax & 0x7FFF);
                    fmax1 = (float)((pstate->nQ3MinMax >> 16) & 0x7FFF);
                    fmin2 = (float)(pstate->nQ0MinMax & 0x7FFF);
                    fmax2 = (float)((pstate->nQ0MinMax >> 16) & 0x7FFF);
                    eshape1 = (eMIXTABLEID)((curves >> 20) & 0xF);
                    eshape2 = (eMIXTABLEID)((curves >> 28) & 0xF);
                    break;
            }

            if (fdist1 > fmax1 && fdist1 > fmax2)
            {
                // Out of range of both edges.
                p3Dproc->p3DMixCtlData_U->dBRolloff = kSilencedB;
                p3Dproc->p3DMixCtlData_U->q15Rolloff = 0;
                p3Dproc->p3DMixCtlData_U->DopplerCents = 0;
            }
            else
            {
                if (fdist1 < fmin1)
                {
                    fdist1 = fmin1;
                }

                if (fdist2 < fmin2)
                {
                    fdist2 = fmin2;
                }

                if (fdist1 > fmax1)
                {
                    fdist1 = fmax1;
                }

                if (fdist2 > fmax2)
                {
                    fdist2 = fmax2;
                }

                qDist[0] = (int)(((fdist1 - fmin1) / (fmax1 - fmin1)) * 32767.0f);
                qDist[1] = (int)(((fdist2 - fmin2) / (fmax2 - fmin2)) * 32767.0f);

                p3Dproc->p3DMixCtlData_U->q15Rolloff = NFSMixShape::GetAzimShapeOutput(eshape1, eshape2, qDist, nrelazimuth);
                p3Dproc->p3DMixCtlData_U->dBRolloff = NFSMixShape::GetdBFromQ15(p3Dproc->p3DMixCtlData_U->q15Rolloff);

                // Doppler: the low half of the curve IDs is the speed of sound (hundredths); 0 means no doppler.
                const int nsoundspeed = pstate->nCURVEID_DOPPLER & 0xFFFF;

                if (nsoundspeed != 0)
                {
                    const float fsoundspeed = (float)nsoundspeed;
                    int *pinputs = p3Dproc->p3DMixCtlData_U->pInputs;
                    const int flags = pinputs[kConnectedSlot];
                    float fdist;
                    float fcents;

                    if (disttype == 1)
                    {
                        fdist = (float)pinputs[Nicotine::DMix3DIO::DIST_TO_PLAYER] * 0.01f;

                        if ((flags & kPlayerVelocityInvalid) == 0)
                        {
                            float fspeed = (float)pinputs[Nicotine::DMix3DIO::VEL_DELTA_CAR] * 0.01f + fsoundspeed;

                            if (fspeed <= 0.0f)
                            {
                                fspeed = fsoundspeed;
                            }

                            fcents = (float)NFSMixShape::GetCentsFromPitchMult(fsoundspeed / fspeed);
                        }
                        else
                        {
                            p3Dproc->p3DMixCtlData_U->pInputs[kConnectedSlot] &= ~kPlayerVelocityInvalid;
                            fcents = 0.0f;
                        }
                    }
                    else
                    {
                        fdist = (float)pinputs[Nicotine::DMix3DIO::DIST_TO_CAMERA] * 0.01f;

                        if ((flags & kCameraVelocityInvalid) == 0)
                        {
                            float fspeed = (float)pinputs[Nicotine::DMix3DIO::VEL_DELTA_CAM] * 0.01f + fsoundspeed;

                            if (fspeed <= 0.0f)
                            {
                                fspeed = fsoundspeed;
                            }

                            fcents = (float)NFSMixShape::GetCentsFromPitchMult(fsoundspeed / fspeed);
                        }
                        else
                        {
                            p3Dproc->p3DMixCtlData_U->pInputs[kConnectedSlot] &= ~kCameraVelocityInvalid;
                            fcents = 0.0f;
                        }
                    }

                    if (p3Dproc->p3DMixCtlData_U->fPrevDeltaDist == 0.0f)
                    {
                        p3Dproc->p3DMixCtlData_U->fPrevDeltaDist = 1.0f;
                    }

                    if (fdist > p3Dproc->p3DMixCtlData_U->fPrevDist)
                    {
                        p3Dproc->p3DMixCtlData_U->fPrevDeltaDist = fdist - p3Dproc->p3DMixCtlData_U->fPrevDist;
                    }
                    else
                    {
                        p3Dproc->p3DMixCtlData_U->fPrevDeltaDist = p3Dproc->p3DMixCtlData_U->fPrevDist - fdist;
                    }

                    p3Dproc->p3DMixCtlData_U->fPrevDist = fdist;
                    p3Dproc->p3DMixCtlData_U->DopplerCents +=
                        (int)((fcents - (float)p3Dproc->p3DMixCtlData_U->DopplerCents) * DOPPLER_SMOOTHING_FACTOR);
                }
            }
        }
        else
        {
            p3Dproc->p3DMixCtlData_U->dBRolloff = kSilencedB;
            p3Dproc->p3DMixCtlData_U->q15Rolloff = 0;
            p3Dproc->p3DMixCtlData_U->azimuth = 0;
            p3Dproc->p3DMixCtlData_U->DopplerCents = 0;
        }
    }
}

/**
  \brief Builds the whole map in one go (test path): counts, allocates, creates every state copy and its
         channels, then connects it.
*/
// 0x831C8700
void NFSMixMap::TestSETAllocationParams()
{
    m_pMMHdr = (stMixMapHeader *)m_pMixMap;
    PreProcessMixMap();
    AllocateDMixIOArrays();
    AllocateMixerMemory();

    for (int nstate = 0; nstate < mNumStates; ++nstate)
    {
        for (int ncopy = 0; ncopy < m_StateRefCount[nstate]; ++ncopy)
        {
            CreateMainMapState(nstate, m_StateRefCount[nstate], ncopy);
        }
    }

    AllocateInputArrays();

    for (int nstate = 0; nstate < mNumStates; ++nstate)
    {
        for (int ncopy = 0; ncopy < m_StateRefCount[nstate]; ++ncopy)
        {
            NFSMixMapState *pstate = m_pStateProcs[nstate]->GetMixMapProc(ncopy);
            pstate->CreateSubMixChannels();
            pstate->CreateMasterMixChannels();
        }
    }

    InitMainMapStates();
}
