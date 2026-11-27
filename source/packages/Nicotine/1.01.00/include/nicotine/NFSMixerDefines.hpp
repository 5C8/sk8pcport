// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Nicotine mixer definitions: the mix map's object IDs and masks, curve shapes, envelopes, and the
/// headers, parameters and run-time data of mix controls, mix channels, 3D mix controls and event mix controls.
/// The library shipped without debug info, so this header was rebuilt from the binary (the layouts from
/// the code that uses them, names from the Skate 2 PDB and Skate It's DWARF, Nicotine 1.02.00).

#ifndef NICOTINE_NFSMIXERDEFINES_HPP
#define NICOTINE_NFSMIXERDEFINES_HPP

#if defined _MSC_VER
    #pragma once
#endif

/// Shapes of the mixer's curve tables (NFSMixShape::GetCurveOutput): equal power, squared equal
/// power, one minus equal power and linear, each falling (DWN) and rising (UP).
enum eMIXTABLEID
{
    SHAPE_DWN_EQPWR = 0,
    SHAPE_UP_EQPWR = 1,
    SHAPE_DWN_EQPWR_SQ = 2,
    SHAPE_UP_EQPWR_SQ = 3,
    SHAPE_DWN_ONE_MIN_EQPWR = 4,
    SHAPE_UP_ONE_MIN_EQPWR = 5,
    SHAPE_DWN_ONE_MIN_EQPWR_SQ = 6,
    SHAPE_UP_ONE_MIN_EQPWR_SQ = 7,
    SHAPE_DWN_LINEAR = 8,
    SHAPE_UP_LINEAR = 9,
    MAX_SHAPE_TYPES = 10,
};

/// Type of a mix map object, in the top three bits of its ID (MIX_OBJ_TYPE_MASK).
enum eMIX_OBJ_TYPE
{
    MIX_OBJ_TYPE_MIXCTL = 0,
    MIX_OBJ_TYPE_MIXCH = 536870912,
    MIX_OBJ_TYPE_SFX = 1073741824,
    MIX_OBJ_TYPE_SFXCTL = 1610612736,
    MIX_OBJ_TYPE_3DMIXCTL = -2147483648,
    MIX_OBJ_TYPE_EVT = -1610612736,
    MIX_OBJ_TYPE_EVT_INP = -1342177280,
    MIX_OBJ_TYPE_MIXCHID = -1073741824,
    MIX_OBJ_TYPE_RESERVED = -536870912,
    MIX_OBJ_TYPE_MASK = -536870912,
};

/// Bit fields of the mix map's object, input and channel IDs.
enum eMIXOBJ_MASK
{
    MIXCTLIN_INDEX_MASK = 255,
    MIXCTLIN_STATE_MASK = 16711680,
    MIXCTLIN_OBJID_MASK = 458752,
    MIXCTLIN_MAPID_MASK = 3840,
    MIXCTLIN_CURVETYPE_MASK = 251658240,
    MIXCHIN_INDEX_MASK = 255,
    MIXCHIN_STATE_MASK = 16711680,
    MIXCHIN_MIXCH_TYPE_MASK = 983040,
    MIXCHIN_MAPID_MASK = 3840,
    MIXCHIN_CURVETYPE_MASK = 520093696,
    MIXCH_TYPE_MASK = 251658240,
    SFXIN_INPUT_MASK = 15,
    SFXIN_OBJ_INDEX_MASK = 65520,
    SFXIN_GROUP_MASK = 16711680,
    SFXIN_CURVETYPE_MASK = 520093696,
    SFXCTLIN_INPUT_MASK = 15,
    SFXCTLIN_OBJ_INDEX_MASK = 65520,
    SFXCTLIN_GROUP_MASK = 16711680,
    SFXCTLIN_CURVETYPE_MASK = 520093696,
    _3DMIXCTLIN_INPUT_MASK = 15,
    _3DMIXCTLIN_OBJ_INDEX_MASK = 65520,
    _3DMIXCTLIN_GROUP_MASK = 16711680,
    _3DMIXCTLIN_CURVETYPE_MASK = 520093696,
    EVTIN_INPUT_MASK = 15,
    EVTIN_EVENT_TYPE_MASK = 65520,
    EVTIN_EVT_GROUP_MASK = 16711680,
    EVTIN_TYPE_MASK = 520093696,
    EVTID_TRIGGERED_FINISH_MASK = 256,
    EVTID_ALLPASS_CONTROL = 512,
    EVTID_RETRIGGERABLE_CONTROL = 1024,
    MIXCHID_INDEX_MASK = 65535,
    MIXCHID_NUM_INPUTS_MASK = 16711680,
    MIXCHID_MIXCH_TYPE_MASK = 268435456,
    MIXCHID_MIXCH_FORMAT_MASK = 251658240,
    EXT_PRESET_TYPE_MASK = 251658240,
};

/// Envelope type of an event mix control.
enum eDMIXENVELOPS
{
    DMENV_AR = 0,
    DMENV_ASR = 1,
    DMENV_ATR = 2,
    DMENV_ADSR = 3,
    DMENV_LFO = 4,
};

/// Stage of an event mix control's envelope.
enum eEnvelopeStage
{
    eEnvelopeStage_Off = 0,
    eEnvelopeStage_Attack = 1,
    eEnvelopeStage_Decay = 2,
    eEnvelopeStage_Sustain = 3,
    eEnvelopeStage_Release = 4,
};

/// Header of a mix map: its ID, number of states and the offsets of the state table and dynamic map.
struct stMixMapHeader
{
    int MixMapID;
    int NumStates;
    int StateTableOffset;
    int DynamicMapOffset;
};

/// Header of one state of a mix map: the state's index and the offsets of its object data.
struct stMixMapStateHdr
{
    int StateIndex;
    int OffsetMixCtlData;
    int Offset3DMixCtlData;
    int OffsetSubMixData;
    int OffsetMasterMixData;
    int OffsetPresetData;
    int OffsetEventCtlData;
    int Offset_Reserved_07;
};

/// Section headers of a state's mix controls, 3D mix controls, events and mix channels.
struct stMixCtlHdr
{
    int NumMixCtls;
    int NumNewMixDataProcs;
    int NumMainMixDataProcs;
    int NumMainMixCtlOut;
};

struct st3DMixCtlHdr
{
    int Num3DMixCtls;
    int NumMainMap3DMixCtls;
    int Reserved_02;
    int Reserved_03;
};

struct stMixEventHdr
{
    int NumEvents;
    int Reserved_01;
    int Reserved_02;
    int Reserved_03;
};

struct stMixChHdr
{
    int NumMixChannels;
    int NumUniqueSFXOBJs;
    int NumMainIn;
    int NumSecIn;
};

/// Map data of a mix control (input ID, scale count and swing) and its curve processor.
struct stMixCtlParams
{
    int nINPUTID;
    int nUScaleCntSwing;
};

struct stCurveDataProc
{
    int nINPUTID;
    int *pInputParam;
    int dBOutput;
    int Q15Output;
};

/// Run-time data of a mix control: shared by every copy of a state (_S) and per copy (_U).
struct stMixCtlSharedData
{
    stMixCtlParams *pstMixCtlParms;
    int MIXCTLOBJID;
    int nOffset;
    int nRatio;
};

struct stMixCtlUniqueData
{
    stCurveDataProc *pstCurveData;
    int **ppScaleRatios;
    int CmpdBOut;
};

struct stMixCtlProc
{
    stMixCtlSharedData *psdata;
    stMixCtlUniqueData *pudata;
};

/// Map data and run-time data of a sub mix channel.
struct stSubMixChParams
{
    int MIXCHID;
    int UpperLowerSwing;
};

struct stMixChSharedData
{
    stSubMixChParams *pMapParams;
    int MIXCHINID;
    int NumInputs;
};

struct stMixChUniqueData
{
    int *pInputs;
    int Output;
};

struct stSubMixChProc
{
    stMixChSharedData *pMixChData_S;
    stMixChUniqueData *pMixChData_U;
};

/// Map data of a 3D mix control: per camera state, its curve IDs and distance ranges.
struct st3DStateParams
{
    int n3DSTATEINFOID;
    int nCURVEID_DOPPLER;
    int nQ0MinMax;
    int nQ1MinMax;
    int nQ2MinMax;
    int nQ3MinMax;
};

struct st3DMixCtlParams
{
    int nINPUTID;
    st3DStateParams StateParams;
};

/// Run-time data of a 3D mix control (azimuth, distance rolloff and doppler of a positional voice).
struct st3DMixCtlSharedData
{
    st3DMixCtlParams *pMapParams;
    st3DStateParams *pCurStateParams;
    int CurCamState;
    int PrevCamState;
    int msSinceCamTrans;
};

struct st3DMixCtlUniqueData
{
    int nINPUTID;
    int *pInputs;
    int azimuth;
    int dBRolloff;
    int q15Rolloff;
    int DopplerCents;
    float fPrevDist;
    float fPrevDeltaDist;
};

struct st3DMixCtlProc
{
    st3DMixCtlSharedData *p3DMixCtlData_S;
    st3DMixCtlUniqueData *p3DMixCtlData_U;
};

/// Map data and run-time data of a master mix channel (the channels the sound objects read).
struct stMasterMixChParams
{
    int MIXCHID;
    int MixData;
    int SFXOBJID;
};

struct stMasterMixChSharedData
{
    stMasterMixChParams *pMapParams;
    int MIXCHINID;
    int NumInputs;
    int *pPRESETS;
};

struct stMasterMixChUniqueData
{
    int outputID;
    int *pInputs;
    int Output;
    st3DMixCtlProc **p3DData;
    int *pOutputs;
};

struct stMasterMixChProc
{
    stMasterMixChSharedData *pMixChData_S;
    stMasterMixChUniqueData *pMixChData_U;
};

/// Map data of an event mix control: its ID, scale count and swing, trigger input and envelope parameters.
struct stMixEvtParams
{
    int nEVTCTLID;
    int nUScaleCntSwing;
    int nTriggerID;
    int nParam_00;
    int nParam_01;
    int nParam_02;
};

/// Run-time data of an event mix control.
struct stEvtMixCtlSharedData
{
    stMixEvtParams *pMapParms;
    int nOffset;
    int nRatio;
};

struct stEvtMixCtlUniqueData
{
    eEnvelopeStage eCurrentStage;
    float msStageElapsed;
    int qStart;
    float msStart;
    int *pTriggerPtr;
    int **ppScaleRatios;
    int output;
    int qoutput;

    /**
      \brief Resets the envelope: off, at its start, with no output (the trigger and scale pointers stay).
    */
    // 0x831C3588
    void ClearAll()
    {
        msStageElapsed = 0.0f;
        qStart = 0;
        msStart = 0.0f;
        eCurrentStage = eEnvelopeStage_Off;
        qoutput = 0;
        output = 0;
    }
};

struct stEvtMixCtlProc
{
    stEvtMixCtlSharedData *pData_S;
    stEvtMixCtlUniqueData *pData_U;
};

/// The object procedure tables of one state of a mix map.
struct stMixStateParams
{
    stMixCtlProc *pMixCtlProcs;
    stSubMixChProc *pSubMixChProcs;
    stMasterMixChProc *pMasterMixChProcs;
    st3DMixCtlProc *p3DMixCtlProc;
    stEvtMixCtlProc *pEvtMixCtlProc;
};

/// A point of a mix shape (azimuth curves).
struct stMixShapeDist
{
    int ndx;
    int ndy;
};

/// Debug print selection of the mixer (Nicotine::eDMXDEBUGPRINT bits; IDynamicMixer::SetDebugPrintStatus).
extern int dmxdbgprintctl;

#endif // NICOTINE_NFSMIXERDEFINES_HPP
