// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The commands of the animation command system: 8-byte basic, data and fetch command formats
/// (bitfields, times and coefficients in fixed point) and the functions that fill a command.

#ifndef SOURCE_CMDLIB_CMN_USERCMDS_H
#define SOURCE_CMDLIB_CMN_USERCMDS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "DataBuf.h"
#include "xcore/impl/print.h"

#include <math.h>

// Fixed-point steps of the packed command fields: a value is stored as floor(value * precision).
static const float BlendCoefPrecision = 8191.0f;       // mInputCoef (13 bits): coefficients 0 to 1
static const float ScaleCoefPrecision = 819.1f;        // mInputCoef as a scale factor: 0 to 10
static const float FrameTimePrecision = 1456.35f;      // mPrevTime (18 bits): up to 3 minutes
static const float FrameDeltaTimePrecision = 1023.5f;  // mDeltaTime (11 bits): up to 2 seconds

/// Bits of a fetch command's previous time (mPrevTime).
enum { FrameTime_BITS = 18 };

namespace AnimCmdSys {

// The class members below sit on the lines they have in the original userCmds.h (blank lines keep
// them there): their asserts pass __LINE__, and these are the binary's values.






















/// A basic command (blend, channel blend, n-blend, mirror, pose, SQT and scale commands): its type,
/// output id, coefficient or scale factor (fixed point), two inputs (fixed or dynamic data ids)
/// and a start id (a bone, or a flag of the command).
class BasicCommand
{
    unsigned int mType : 5;
    unsigned int mOutput : 12;
    unsigned int mInputCoef : 13;
    unsigned int mInputId1Fixed : 1;
    unsigned int mInputId2Fixed : 1;
    unsigned int mInputId1 : 12;
    unsigned int mInputId2 : 12;
    unsigned int mStartId : 8;

public:
    CMDID GetType() { return (CMDID)mType; }
    void SetType(int newid) { mType = newid; }

    unsigned int GetInputId1() { return mInputId1; }
    void SetInputId1(unsigned int value) { mInputId1 = value; XCORE_ASSERT(mInputId1 == value); }
    unsigned int GetInputId2() { return mInputId2; }
    void SetInputId2(unsigned int value) { mInputId2 = value; XCORE_ASSERT(mInputId2 == value); }
    float GetInputCoef() { return mInputCoef * (1.0f / BlendCoefPrecision); }
    void SetInputCoef(float value) { mInputCoef = (unsigned int)floor(value * BlendCoefPrecision); XCORE_ASSERT(mInputCoef == (unsigned int)floor(value * BlendCoefPrecision)); }
    // Scale commands keep their scale factor in the coefficient field.
    float GetScaleFactor() { return mInputCoef * (1.0f / ScaleCoefPrecision); }
    void SetScaleFactor(float value) { mInputCoef = (unsigned int)floor(value * ScaleCoefPrecision); XCORE_ASSERT(mInputCoef == (unsigned int)floor(value * ScaleCoefPrecision)); }

    unsigned int GetStartId() { return mStartId; }
    void SetStartId(unsigned int value) { mStartId = value; XCORE_ASSERT(mStartId == value); }

    // Mirror and scale commands keep their trajectory use in the second input.
    TrajectoryUse GetUseTraj() { return (TrajectoryUse)mInputId2; }
    void SetUseTraj(TrajectoryUse useTraj) { mInputId2 = useTraj; XCORE_ASSERT(mInputId2 == (unsigned int)useTraj); }

    int GetOutput() { return mOutput; }
    void SetOutput(unsigned int value) { mOutput = value; XCORE_ASSERT(mOutput == value); }

    bool GetFixedInputId1() { return mInputId1Fixed != 0; }
    void SetFixedInputId1(bool inputId1Fixed) { mInputId1Fixed = inputId1Fixed; XCORE_ASSERT(mInputId1Fixed == inputId1Fixed); }
    bool GetFixedInputId2() { return mInputId2Fixed != 0; }
    void SetFixedInputId2(bool inputId2Fixed) { mInputId2Fixed = inputId2Fixed; XCORE_ASSERT(mInputId2Fixed == inputId2Fixed); }
};











/// A data command (extract data, set data, reuse buffer): its type, the data id (fixed or dynamic),
/// data type, callback id, number of units and the data pointer.
class DataCommand
{
    unsigned int mType : 5;
    unsigned int mDataId : 12;
    unsigned int mDataType : 2;
    unsigned int mUseCallback : 4;
    unsigned int mNumUnits : 8;
    unsigned int mFixedDataId : 1;
    void *mDataPtr;

public:


    CMDID GetType();
    void SetType(int);
    void *GetDataPtr() { return mDataPtr; }
    unsigned int GetDataId() { return mDataId; }
    void SetDataPtr(void *ptr) { mDataPtr = ptr; }
    void SetDataId(unsigned int id) { mDataId = id; XCORE_ASSERT(mDataId == id); }
    DataTypes GetDataType() { return (DataTypes)mDataType; }
    void SetDataType(unsigned int newdatatype) { mDataType = newdatatype; XCORE_ASSERT(mDataType == newdatatype); }
    unsigned int GetUseCallback() { return mUseCallback; }
    void SetUseCallback(unsigned int newUseCallback) { mUseCallback = newUseCallback; XCORE_ASSERT(mUseCallback == newUseCallback); }
    unsigned int GetNumUnits() { return mNumUnits; }
    void SetNumUnits(unsigned int numUnits) { mNumUnits = numUnits; XCORE_ASSERT(mNumUnits == numUnits); }
    bool GetFixedDataId() { return mFixedDataId != 0; }
    void SetFixedDataId(bool fixedDataId) { mFixedDataId = fixedDataId; XCORE_ASSERT(mFixedDataId == (unsigned int)fixedDataId); }
};













/// A fetch command (fetch pose, fetch): its type, the animation GUID, the previous time and the
/// current time as a delta from it (fixed point), output id, the blend frames flag (mBensBit) and
/// whether the animation looped between the two times.
class FetchCommand
{
    unsigned int mType : 5;
    unsigned int mDeltaTime : 11;
    unsigned int mGUID : 16;
    unsigned int mPrevTime : 18;
    unsigned int mOutput : 12;
    unsigned int mBensBit : 1;
    unsigned int mLoops : 1;

public:



    CMDID GetType();
    void SetType(int);
    bool GetLoops() { return mLoops != 0; }
    void SetLoops(unsigned int value)
    {
        // One loop at most: more are clamped to one, with a warning.
        if (value >= 1)
        {
            mLoops = 1;
            if (value > 1)
                xcore::ConsolePrintFunction("ACS Warning::Fetch NumLoops = %d exceeds 1 - clamping to 1\n", value);
        }
        else
            mLoops = 0;
    }
    unsigned int GetGUID() { return mGUID; }
    void SetGUID(unsigned int value) { mGUID = value; XCORE_ASSERT(mGUID == value); }
    float GetPrevTime() { return mPrevTime * (1.0f / FrameTimePrecision); }
    void SetPrevTime(float value)
    {
        XCORE_ASSERT((value >=0) && (value < (1 << FrameTime_BITS)));
        mPrevTime = (unsigned int)floor(value * FrameTimePrecision);
        XCORE_ASSERT_MSG(mPrevTime == (unsigned int)floor(value * FrameTimePrecision), "ACS Error:: Make sure your animation length is less than 3 minutes\n");
        XCORE_ASSERT_MSG(fabs(GetPrevTime() - value) < (1.0f / FrameTimePrecision), "ACS::Error:: Error in prevTime compression - unexpected imprecision - see Lisa\n");
    }
    float GetCurrTime()
    {
        if (mLoops)
            return mDeltaTime * (1.0f / FrameDeltaTimePrecision);
        else
            return GetPrevTime() + mDeltaTime * (1.0f / FrameDeltaTimePrecision);
    }
    void SetCurrTime(float value)
    {
        XCORE_ASSERT((value >=0));
        // The current time is stored as its delta from the previous time, or, when the animation
        // looped (the time went back), as the time since the loop start.
        float prevTime = GetPrevTime();
        if (value < prevTime - (1.0f / FrameTimePrecision))
        {
            // (Each loop message is on the other case, as in the binary.)
            XCORE_ASSERT_MSG(GetLoops(), "ACS Error:: Fetch is saying looped, but times do not reflect this\n");
            mDeltaTime = (unsigned int)floor(value * FrameDeltaTimePrecision);
            XCORE_ASSERT(mDeltaTime == (unsigned int)floor(value * FrameDeltaTimePrecision));
        }
        else
        {
            // Within one time step of the previous time counts as no change.
            XCORE_ASSERT_MSG(!GetLoops(), "ACS Error:: Fetch is saying not looped, but times do not reflect this\n");
            float deltaTime = value - prevTime;
            if (fabs(deltaTime) <= (1.0f / FrameTimePrecision)) deltaTime = 0.0f;
            mDeltaTime = (unsigned int)floor(deltaTime * FrameDeltaTimePrecision);
            XCORE_ASSERT_MSG(mDeltaTime == (unsigned int)floor(deltaTime * FrameDeltaTimePrecision), "ACS Error:: Make sure delta between prev and currtime is < 2 seconds\n");
            // Read back, the time may be off by two delta steps and one time step.
            XCORE_ASSERT_MSG(fabs(GetCurrTime() - value) < (2.0f / FrameDeltaTimePrecision + 1.0f / FrameTimePrecision), "ACS::Error:: Error in currTime compression - unexpected imprecision - see Lisa\n");
        }
    }

    int GetOutput() { return mOutput; }
    void SetOutput(unsigned int value) { mOutput = value; XCORE_ASSERT(mOutput == value); }

    int GetBlendFrames() { return mBensBit != 0; }
    void SetBlendFrames(bool blend) { mBensBit = blend; XCORE_ASSERT(mBensBit == (unsigned int)blend); }
};





/// One command of the command buffer (8 bytes): a basic, fetch or data command, as its type says
/// (GetFormatType). The getters assert that the command has their format.
class Command
{
public:
    union
    {
        BasicCommand Bcmd;
        FetchCommand Fcmd;
        DataCommand Dcmd;
    };

    Command();
    ~Command();

    // The output id: a data command's is its data id (the same bits as a basic command's output).








    unsigned int GetOutput()
    {
        switch (GetFormatType())
        {
        case BasicCmd:
            return Bcmd.GetOutput();

        case DataCmd:
            return Dcmd.GetDataId();

        case FetchCmd:
            return Fcmd.GetOutput();

        default:
            XCORE_ASSERT_MSG(0, "GetOutput::Invalid internal command type\n");
            return 0;
        }
    }









    CMDID GetType() { return Bcmd.GetType(); }
    void SetType(int newid) { Bcmd.SetType(newid); }

    // Basic command fields.


    unsigned int GetInputId1() { XCORE_ASSERT(GetFormatType() == BasicCmd); return Bcmd.GetInputId1(); }
    unsigned int GetInputId2() { XCORE_ASSERT(GetFormatType() == BasicCmd); return Bcmd.GetInputId2(); }
    unsigned int GetStartId() { XCORE_ASSERT(GetFormatType() == BasicCmd); return Bcmd.GetStartId(); }

    float GetInputCoef() { XCORE_ASSERT(GetFormatType() == BasicCmd); return Bcmd.GetInputCoef(); }
    float GetScaleFactor() { XCORE_ASSERT(GetFormatType() == BasicCmd); return Bcmd.GetScaleFactor(); }
    TrajectoryUse GetUseTraj() { XCORE_ASSERT(GetFormatType() == BasicCmd); return Bcmd.GetUseTraj(); }
    bool GetFixedInputId1() { XCORE_ASSERT(GetFormatType() == BasicCmd); return Bcmd.GetFixedInputId1(); }
    bool GetFixedInputId2() { XCORE_ASSERT(GetFormatType() == BasicCmd); return Bcmd.GetFixedInputId2(); }

    void SetInputId1(unsigned int value) { Bcmd.SetInputId1(value); }
    void SetInputId2(unsigned int value) { Bcmd.SetInputId2(value); }
    void SetStartId(unsigned int value) { Bcmd.SetStartId(value); }
    void SetInputCoef(float value) { Bcmd.SetInputCoef(value); }
    void SetScaleFactor(float value) { Bcmd.SetScaleFactor(value); }
    void SetUseTraj(TrajectoryUse useTraj) { Bcmd.SetUseTraj(useTraj); }
    void SetFixedInputId1(bool inputId1Fixed) { Bcmd.SetFixedInputId1(inputId1Fixed); }
    void SetFixedInputId2(bool inputId2Fixed) { Bcmd.SetFixedInputId2(inputId2Fixed); }


    void SetOutput(unsigned int value) { Bcmd.SetOutput(value); }

    // Data command fields.

    void *GetDataPtr() { XCORE_ASSERT(GetFormatType() == DataCmd); return Dcmd.GetDataPtr(); }
    unsigned int GetDataId() { XCORE_ASSERT(GetFormatType() == DataCmd); return Dcmd.GetDataId(); }
    DataTypes GetDataType() { XCORE_ASSERT(GetFormatType() == DataCmd); return Dcmd.GetDataType(); }
    unsigned int GetUseCallback() { XCORE_ASSERT(GetFormatType() == DataCmd); return Dcmd.GetUseCallback(); }
    unsigned int GetNumUnits() { XCORE_ASSERT(GetFormatType() == DataCmd); return Dcmd.GetNumUnits(); }
    bool GetFixedDataId() { XCORE_ASSERT(GetFormatType() == DataCmd); return Dcmd.GetFixedDataId(); }

    void SetDataPtr(void *ptr) { Dcmd.SetDataPtr(ptr); }
    void SetDataId(unsigned int id) { Dcmd.SetDataId(id); }
    void SetDataType(int newdatatype) { Dcmd.SetDataType(newdatatype); }
    void SetUseCallback(unsigned int newUseCallback) { Dcmd.SetUseCallback(newUseCallback); }
    void SetNumUnits(unsigned int NumUnits) { Dcmd.SetNumUnits(NumUnits); }
    void SetFixedDataId(bool fixedDataId) { Dcmd.SetFixedDataId(fixedDataId); }

    // Fetch command fields.
    unsigned int GetGUID() { XCORE_ASSERT(GetFormatType() == FetchCmd); return Fcmd.GetGUID(); }
    bool GetLoops() { XCORE_ASSERT(GetFormatType() == FetchCmd); return Fcmd.GetLoops(); }
    float GetPrevTime() { XCORE_ASSERT(GetFormatType() == FetchCmd); return Fcmd.GetPrevTime(); }
    float GetCurrTime() { XCORE_ASSERT(GetFormatType() == FetchCmd); return Fcmd.GetCurrTime(); }
    int GetBlendFrames() { XCORE_ASSERT(GetFormatType() == FetchCmd); return Fcmd.GetBlendFrames(); }

    void SetLoops(unsigned int value) { Fcmd.SetLoops(value); }
    void SetGUID(unsigned int value) { Fcmd.SetGUID(value); }
    void SetPrevTime(float value) { Fcmd.SetPrevTime(value); }
    void SetCurrTime(float value) { Fcmd.SetCurrTime(value); }

    void SetFetchOutput(unsigned int value) { Fcmd.SetOutput(value); }
    void SetBlendFrames(bool blend) { Fcmd.SetBlendFrames(blend); }

protected:
    /// The format of the command, by its type: data commands (extract, set, reuse buffer), fetch
    /// commands (fetch pose, fetch), the rest basic.
    CMDFORMATID GetFormatType()
    {
        switch (GetType())
        {
        case EXTRACTDATA:
        case SETDATA:
        case REUSEBUFFER:
            return DataCmd;

        case FETCHPOSE:
        case FETCHTRAJ:
            return FetchCmd;

        default:
            return BasicCmd;
        }
    }
};

// The functions below fill a command: its inputs (data ids, and whether each is a fixed buffer),
// parameters and output, then its type.

// 0x83789BF8
inline void SetBlendCommand(unsigned int b1, bool b1Fixed, unsigned int b2, bool b2Fixed, float blendcoef, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(b1);
    cmd->SetFixedInputId1(b1Fixed);
    cmd->SetInputId2(b2);
    cmd->SetFixedInputId2(b2Fixed);
    cmd->SetInputCoef(blendcoef);
    cmd->SetOutput(outId);
    cmd->SetType(BLEND);
}

// 0x83789DB8
inline void SetNBlendCommand(unsigned int nblendId, unsigned int Dim, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(nblendId);
    cmd->SetInputId2(Dim);
    cmd->SetOutput(outId);
    cmd->SetType(NBLEND);
}

// 0x83789E80
inline void SetChannelBlendCommand(unsigned int b1, bool b1Fixed, unsigned int b2, bool b2Fixed, float coefmultiplier, bool channelFromFirstOperand, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(b1);
    cmd->SetFixedInputId1(b1Fixed);
    cmd->SetInputId2(b2);
    cmd->SetFixedInputId2(b2Fixed);
    cmd->SetInputCoef(coefmultiplier);
    cmd->SetStartId(channelFromFirstOperand);
    cmd->SetOutput(outId);
    cmd->SetType(CHANNELBLEND);
}

// 0x8378A078
inline void SetMirrorCommand(unsigned int mId, bool mIdFixed, TrajectoryUse MirrorTrajectoryUse, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(mId);
    cmd->SetFixedInputId1(mIdFixed);
    cmd->SetOutput(outId);
    cmd->SetUseTraj(MirrorTrajectoryUse);
    cmd->SetType(MIRROR);
}

// 0x8378A178
inline void SetPoseCommand(unsigned int pId, bool pIdFixed, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(pId);
    cmd->SetFixedInputId1(pIdFixed);
    cmd->SetOutput(outId);
    cmd->SetType(POSE);
}

// 0x8378A248
inline void SetSQTtoLocalCommand(unsigned int sqtId, bool sqtIdFixed, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(sqtId);
    cmd->SetFixedInputId1(sqtIdFixed);
    cmd->SetOutput(outId);
    cmd->SetType(SQTTOLOCAL);
}

// 0x8378A318
inline void SetLocaltoGlobalCommand(unsigned int localMat, bool localMatFixed, unsigned int globalMat, Command *__restrict cmd)
{
    cmd->SetInputId1(localMat);
    cmd->SetFixedInputId1(localMatFixed);
    cmd->SetOutput(globalMat);
    cmd->SetType(LOCALTOGLOBAL);
}

// 0x8378A3E8
inline void SetPoseWithMatMultCommand(unsigned int pId, bool pIdFixed, unsigned int mId, bool mIdFixed, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(pId);
    cmd->SetFixedInputId1(pIdFixed);
    cmd->SetInputId2(mId);
    cmd->SetFixedInputId2(mIdFixed);
    cmd->SetOutput(outId);
    cmd->SetType(POSEWITHMATMULT);
}

// 0x8378A528
inline void SetExtractDataCommand(DataTypes dId, void *pData, unsigned int DataId, bool dataFixed, Command *__restrict cmd, unsigned char UseCallback)
{
    cmd->SetDataPtr(pData);
    cmd->SetDataId(DataId);
    cmd->SetFixedDataId(dataFixed);
    cmd->SetUseCallback(UseCallback);
    cmd->SetDataType(dId);
    cmd->SetType(EXTRACTDATA);
}

// 0x8378A630
inline void SetSetDataCommand(DataTypes dId, const void *pData, unsigned int DataId, Command *__restrict cmd, unsigned char UseCallback, unsigned int numUnits)
{
    cmd->SetDataPtr(const_cast<void *>(pData));
    cmd->SetDataId(DataId);
    cmd->SetFixedDataId(false);
    cmd->SetUseCallback(UseCallback);
    cmd->SetNumUnits(numUnits);
    cmd->SetDataType(dId);
    cmd->SetType(SETDATA);
}

/**
  \brief Fills a set data command that sets data registered by id (fixed data).
  \param pData  With a callback, the value the callback gets; without, the id of the data.
*/
// 0x8378A768
inline void SetSetDataByIdCommand(DataTypes dId, const void *pData, Command *__restrict cmd, unsigned char UseCallbackId)
{
    if (UseCallbackId != 0)
    {
        cmd->SetDataPtr(const_cast<void *>(pData));
        cmd->SetDataId(0);
    }
    else
    {
        cmd->SetDataPtr(NULL);
        cmd->SetDataId((unsigned int)pData);
    }
    cmd->SetFixedDataId(true);
    cmd->SetUseCallback(UseCallbackId);
    cmd->SetDataType(dId);
    cmd->SetType(SETDATA);
}

// dataFixed is not used.
// 0x8378A888
inline void SetReuseBufferCommand(DataTypes dId, unsigned int DataId, bool dataFixed, Command *__restrict cmd)
{
    cmd->SetDataType(dId);
    cmd->SetDataId(DataId);
    cmd->SetType(REUSEBUFFER);
}

// 0x8378A920
inline void SetAddSQTCommand(unsigned int b1, bool b1Fixed, unsigned int b2, bool b2Fixed, bool ChannelFromFirstOperand, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(b1);
    cmd->SetFixedInputId1(b1Fixed);
    cmd->SetInputId2(b2);
    cmd->SetFixedInputId2(b2Fixed);
    cmd->SetStartId(ChannelFromFirstOperand);
    cmd->SetOutput(outId);
    cmd->SetType(ADDSQT);
}

// 0x8378AA90
inline void SetReplaceSQTCommand(unsigned int b1, bool b1Fixed, unsigned int b2, bool b2Fixed, unsigned int StartId, float numSQTs, unsigned int outId, Command *__restrict cmd)
{
    cmd->SetInputId1(b1);
    cmd->SetFixedInputId1(b1Fixed);
    cmd->SetInputId2(b2);
    cmd->SetFixedInputId2(b2Fixed);
    cmd->SetStartId(StartId);
    cmd->SetInputCoef(numSQTs);
    cmd->SetOutput(outId);
    cmd->SetType(REPLACESQT);
}

// 0x8378AC80
inline void SetScaleCommand(unsigned int mId, bool mIdFixed, unsigned int outId, float sf, bool scaleTraj, unsigned int ScaleFromRootBoneId, Command *__restrict cmd)
{
    cmd->SetInputId1(mId);
    cmd->SetFixedInputId1(mIdFixed);
    cmd->SetOutput(outId);
    cmd->SetScaleFactor(sf);
    cmd->SetUseTraj((TrajectoryUse)scaleTraj);
    cmd->SetStartId(ScaleFromRootBoneId);
    cmd->SetType(UNIFORMSCALESQT);
}

// 0x8378AE38
inline void SetFetchPoseCommand(unsigned int PoseGuid, unsigned int DataId, Command *__restrict cmd)
{
    cmd->SetGUID(PoseGuid);
    cmd->SetFetchOutput(DataId);
    cmd->SetType(FETCHPOSE);
}

// 0x8378AEC8
inline void SetFetchCommand(unsigned int AnimGUID, float prevTime, float currTime, unsigned int nLoops, bool blendframes, unsigned int DataId, Command *__restrict cmd)
{
    cmd->SetGUID(AnimGUID);
    cmd->SetLoops(nLoops);
    cmd->SetPrevTime(prevTime);
    cmd->SetCurrTime(currTime);
    cmd->SetBlendFrames(blendframes);
    cmd->SetFetchOutput(DataId);
    cmd->SetType(FETCHTRAJ);
}

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_USERCMDS_H
