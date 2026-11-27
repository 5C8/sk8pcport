// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system's data buffers (SQT, matrix and n-blend lists, Data) and its enums.

#ifndef SOURCE_CMDLIB_CMN_DATABUF_H
#define SOURCE_CMDLIB_CMN_DATABUF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animcommandsystemalloc.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector4.h"
#include "EASTL/utility.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/xallocator.h"

#include <xtl.h>

namespace AnimCmdSys {

/// A bone transform as the anim command system's anim tools process it (48 bytes): scale, rotation
/// and translation; a pose is an array of them, one per bone (animtoolsSQT.cpp, animtoolspose.cpp).
struct SQTDataInternal
{
    rw::math::vpu::Vector4 mScale;
    rw::math::vpu::Quaternion mQuat;
    rw::math::vpu::Vector4 mTrans;
};

} // namespace AnimCmdSys

namespace AnimCmdSys {

struct SQTExt;

/// Error codes of the animation command system: none, a bad command or input, or which of its
/// buffers is full.
enum ACSErrorCode
{
    NO_ACSERRORS = 0,
    CMD_ERROR = 1,
    INPUT_ERROR = 2,
    FETCHSETBUFFER_FULL = 3,
    SQTBUFFER_FULL = 4,
    MATRIXBUFFER_FULL = 5,
    NBLENDBUFFER_FULL = 6,
    CMDBUFFER_FULL = 7,
    ALL_ERRORS = 8,
};

/// How a fetch command takes an animation: one frame, or a blend of frames.
enum ACSFetchMode
{
    FETCHFRAME = 0,
    FETCHBLEND = 1,
    ALL_FETCHES = 2,
};

/// The category a job of the system is scheduled in (IJobScheduler).
enum ACSJobCategory
{
    JOB_CATEGORY_0 = 0,
    JOB_CATEGORY_1 = 1,
    JOB_CATEGORY_2 = 2,
    ALL_CATEGORIES = 3,
};

/// How commands run: at once, or recorded into a command buffer (evaluated, or not).
enum ACSMode
{
    IMMEDIATE = 0,
    CMDBUFFER = 1,
    CMDBUFFERNOEVAL = 2,
    ALL = 3,
};

/// Command formats: basic, data and fetch commands.
enum CMDFORMATID
{
    BasicCmd = 0,
    DataCmd = 1,
    FetchCmd = 2,
    InvalidCmd = 3,
};

/// The commands of the system.
enum CMDID
{
    BLEND = 0,
    CHANNELBLEND = 1,
    NBLEND = 2,
    MIRROR = 3,
    POSE = 4,
    POSEWITHMATMULT = 5,
    SQTTOLOCAL = 6,
    LOCALTOGLOBAL = 7,
    ADDSQT = 8,
    REPLACESQT = 9,
    UNIFORMSCALESQT = 10,
    EXTRACTDATA = 11,
    SETDATA = 12,
    FETCHPOSE = 13,
    FETCHTRAJ = 14,
    REUSEBUFFER = 15,
};

/// Which data a data location refers to: the per-frame (dynamic) lists, or the data registered
/// once (fixed: RegisterFixedSQT, RegisterFixedMatrix).
enum DataBufferTypes
{
    DYNAMIC = 0,
    FIXED = 1,
    ALLDATABUFFTYPES = 2,
};

/// The kinds of data the extract/set data commands move: SQT poses, matrices or floats.
enum DataTypes
{
    SQTID = 0,
    MATRIXID = 1,
    FLOAT = 2,
    ALLDATATYPES = 3,
};

/// How a command treats the trajectory (root motion) bone.
enum TrajectoryUse
{
    DoNotUseTrajectory = 0,
    UseTrajectoryWithAdjtoChildren = 1,
    UseTrajectoryWithoutAdjtoChildren = 2,
};

/// Base of the system's engines (fetch, SQT, set data, pose).
class Engine
{
};

/// The data of a pose job: its pose operations, bones, trajectory node and buffers.
struct PoseJobData
{
    unsigned short numPoseOps;
    unsigned char numBones;
    unsigned char TrajNode;
    unsigned int workBuffer;
    int *BoneList;
    unsigned int jobData;
};

/// A table of pointer pairs (the reuse-buffer outputs of AnimCommandSystemImpl); 16-byte aligned
/// (16 bytes in the PDB).
struct __declspec(align(16)) SQTPtrPairs
{
    eastl::pair<unsigned int,unsigned int> *ptrs;
};

/// The XAllocator singleton: its vector allocator for the animation category holds the lists'
/// buffers.
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;

// The classes below sit on the lines they have in the original DataBuf.h (blank lines keep them
// there): their asserts pass __LINE__, and these are the binary's values.
#line 34
/// A list of SQT buffers (scale, rotation, translation per bone), one pose per entry: mNum in use
/// of mMax_Num, mCurrMax the most in use since the last CleanUp. The constructors, AddNum and
/// OutputSQTs are in dataBuf.cpp.
class SQTList
{
    xcore::XVectorPtr<SQTDataInternal> *mSqts;
    unsigned int mNum;
    unsigned int mMax_Num;
    unsigned int mCurrMax;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::SQTList")
    SQTList(unsigned int s, unsigned int b, bool AllocData);
    SQTList();
    ~SQTList();
    unsigned int GetNum() { return mNum; }
    unsigned int GetMaxNum() { return mMax_Num; }
    xcore::XVectorPtr<SQTDataInternal> GetSQTs(unsigned int id) { return mSqts[id]; }
    void CleanUp() { mNum = 0; mCurrMax = 0; }
    void SetNumToCurrMax()
    {
        XCORE_ASSERT_MSG(mCurrMax <= mMax_Num, "ACS Error:: Cannot set num to invalid currMax\n");
        mNum = mCurrMax;
    }
    void AddNum(int n);
    void OutputSQTs();
};

/// A list of matrix buffers (one Matrix44 per bone), one per entry, used like SQTList: mNum in
/// use of mMax_Num, mCurrMax the most in use since the last CleanUp. The buffers come from the
/// XAllocator's vector allocator for the animation category.
class MatrixList
{
    xcore::XVectorPtr<rw::math::vpu::Matrix44> *mMatrices;
    unsigned int mNum;
    unsigned int mMax_Num;
    unsigned int mCurrMax;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::MatrixList")

    // NumLists buffers of NumBones matrices each (with AllocData false: neither the buffers nor
    // the list of them).
    MatrixList(unsigned int NumLists, unsigned int NumBones, bool AllocData)
        : mMatrices(NULL), mNum(0), mMax_Num(NumLists), mCurrMax(0)
    {
        if (AllocData && NumLists > 0)
        {
            mMatrices = (xcore::XVectorPtr<rw::math::vpu::Matrix44> *)Alloc(sizeof(xcore::XVectorPtr<rw::math::vpu::Matrix44>) * NumLists, "AnimCmd::MatrixList");
            XCORE_ASSERT(mMatrices != 0);
            for (unsigned int i = 0; i < NumLists; i++)
            {
                mMatrices[i] = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<rw::math::vpu::Matrix44>(NumBones, "AnimCmd::MatrixList");
                AllocationAccounting(sizeof(rw::math::vpu::Matrix44) * NumBones, true);
                XCORE_ASSERT(mMatrices[i].GetPtr() != 0);
            }
        }
    }

    ~MatrixList()
    {
        if (mMatrices != NULL)
        {
            for (unsigned int i = 0; i < mMax_Num; i++)
            {
                if (mMatrices[i].GetPtr() != NULL)
                {
                    // Takes off one matrix, not the NumBones the constructor counted.
                    AllocationAccounting(sizeof(rw::math::vpu::Matrix44), false);
                    XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).Free(mMatrices[i]);
                }
            }
            Free(mMatrices, sizeof(xcore::XVectorPtr<rw::math::vpu::Matrix44>) * mMax_Num, "AnimCmd::MatrixList");
        }
    }
    unsigned int GetNum() { return mNum; }
    unsigned int GetMaxNum() { return mMax_Num; }
    xcore::XVectorPtr<rw::math::vpu::Matrix44> GetMatrices(unsigned int idx) { XCORE_ASSERT_MSG(idx < mMax_Num, "ACS Error:: Trying to get a matrix beyond end of buffer"); return mMatrices[idx]; }
    void CleanUp() { mNum = 0; mCurrMax = 0; }

    void AddNum(int n)
    {
        XCORE_ASSERT_MSG(mNum + n <= mMax_Num, "ACS Error:: Exceeded Matrix buffer limit. Verify there is a matching sync for each EndCommandSet, or increase the parameters to initialize the ACS");
        XCORE_ASSERT_MSG((int)(mNum + n) >= 0, "ACS Error:: Underflow Matrix buffer limit. Verify there is a matching sync for each EndCommandSet, or increase the parameters to initialize the ACS");
        mNum += n;
        if (mNum > mCurrMax)
            mCurrMax = mNum;
    }

    void SetNumToCurrMax()
    {
        XCORE_ASSERT_MSG(mCurrMax <= mMax_Num, "ACS Error:: Cannot set num to invalid currMax\n");
        mNum = mCurrMax;
    }
};

/// Most coefficients of one n-blend ("MAX NBlend dimensions" in CmdSys's asserts).
enum { kMaxNBlendDims = 5 };

/// The n-blend lists: per entry, up to kMaxNBlendDims blend coefficients and their SQT ids.
class NBlendList
{
    xcore::XVectorPtr<float> *mBlendCoeffs;
    xcore::XVectorPtr<int> *mSQTIds;
    unsigned int mNum;
    unsigned int mMax_Num;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::NBlendList")

    // NumLists entries of kMaxNBlendDims coefficients and SQT ids, from the XAllocator's vector
    // allocator.
    NBlendList(unsigned int NumLists, bool AllocData)
        : mBlendCoeffs(NULL), mSQTIds(NULL), mNum(0), mMax_Num(NumLists)
    {
        // AllocData is not used: the entries are always allocated.
        if (NumLists > 0)
        {
            mBlendCoeffs = (xcore::XVectorPtr<float> *)Alloc(sizeof(xcore::XVectorPtr<float>) * NumLists, "AnimCmd::NBlendList");
            XCORE_ASSERT(mBlendCoeffs != 0);
            mSQTIds = (xcore::XVectorPtr<int> *)Alloc(sizeof(xcore::XVectorPtr<int>) * mMax_Num, "AnimCmd::NBlendList");
            XCORE_ASSERT(mSQTIds != 0);
            for (unsigned int i = 0; i < NumLists; i++)
            {
                mBlendCoeffs[i] = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<float>(kMaxNBlendDims, "AnimCmd::FloatList");
                AllocationAccounting(sizeof(float) * kMaxNBlendDims, true);
                XCORE_ASSERT(mBlendCoeffs[i].GetPtr() != 0);
                mSQTIds[i] = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<int>(kMaxNBlendDims, "AnimCmd::SQTIDList");
                AllocationAccounting(sizeof(int) * kMaxNBlendDims, true);
                XCORE_ASSERT(mSQTIds[i].GetPtr() != 0);
            }
        }
    }

    // Frees the entries (here an entry is freed before it is counted off) and the lists.
    ~NBlendList()
    {
        if (mBlendCoeffs != NULL)
        {
            for (unsigned int i = 0; i < mMax_Num; i++)
            {
                if (mBlendCoeffs[i].GetPtr() != NULL)
                {
                    XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).Free(mBlendCoeffs[i]);
                    AllocationAccounting(sizeof(float) * kMaxNBlendDims, false);
                }
            }
            Free(mBlendCoeffs, sizeof(xcore::XVectorPtr<float>) * mMax_Num, "AnimCmd::NBlendList");
        }
        if (mSQTIds != NULL)
        {
            for (unsigned int i = 0; i < mMax_Num; i++)
            {
                if (mSQTIds[i].GetPtr() != NULL)
                {
                    XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).Free(mSQTIds[i]);
                    AllocationAccounting(sizeof(int) * kMaxNBlendDims, false);
                }
            }
            Free(mSQTIds, sizeof(xcore::XVectorPtr<int>) * mMax_Num, "AnimCmd::NBlendList");
        }
    }
    unsigned int GetNum() { return mNum; }
    unsigned int GetMaxNum() { return mMax_Num; }
    xcore::XVectorPtr<float> GetNBlendCoefs(unsigned int idx) { XCORE_ASSERT_MSG(idx < mMax_Num, "ACS Error:: Trying to get nblend coefs beyond end of buffer"); return mBlendCoeffs[idx]; }
    xcore::XVectorPtr<int> GetNBlendSQTIds(unsigned int idx) { XCORE_ASSERT_MSG(idx < mMax_Num, "ACS Error:: Trying to get nblend sqts beyond end of buffer"); return mSQTIds[idx]; }
    void CleanUp() { mNum = 0; }

    void AddNum(int n)
    {
        XCORE_ASSERT_MSG(mNum + n <= mMax_Num, "ACS Error:: Exceeded NBLendList buffer limit. Verify there is a matching sync for each EndCommandSet, or increase the parameters to initialize the ACS");
        XCORE_ASSERT_MSG((int)(mNum + n) >= 0, "ACS Error:: Underflow NBLendList buffer limit. Verify there is a matching sync for each EndCommandSet, or increase the parameters to initialize the ACS");
        mNum += n;
    }
};

/// The data locations taken from a list (SQTs or matrices), in order: per entry, its buffer type
/// (dynamic or fixed) and its id in that buffer. Data keeps one for its SQTs and one for its
/// matrices, to give locations back (RemoveLastDataLoc) and to look the last ones up
/// (GetCurrDataLoc and the like).
class BufferTypeList
{
    DataBufferTypes *mBufferType;
    int *mBufferId;
    unsigned int mNum;
    unsigned int mMax_Num;
    unsigned int mCurrMax;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::BuffTypeList")

    // Room for NumBufferTypes entries (with none, no arrays: mBufferId is then left
    // uninitialized, as in the binary).
    BufferTypeList(unsigned int NumBufferTypes)
        : mBufferType(NULL), mNum(0), mMax_Num(NumBufferTypes), mCurrMax(0)
    {
        if (NumBufferTypes > 0)
        {
            mBufferType = (DataBufferTypes *)Alloc(sizeof(DataBufferTypes) * NumBufferTypes, "AnimCmd::BuffTypeList");
            mBufferId = (int *)Alloc(sizeof(int) * mMax_Num, "AnimCmd::BuffTypeList");
        }
    }

    ~BufferTypeList()
    {
        if (mBufferType != NULL)
            Free(mBufferType, sizeof(DataBufferTypes) * mMax_Num, "AnimCmd::BuffTypeList");
        if (mBufferId != NULL)
            Free(mBufferId, sizeof(int) * mMax_Num, "AnimCmd::BuffTypeList");
    }

    // The entries: the number in use, and the buffer type and id of entry idx (asserting
    // idx < mMax_Num). AddEntry appends one, RemoveLastEntry drops the last, CleanUp all of
    // them; mCurrMax stays 0 (AddEntry does not track it). GetMaxNum is declared only (the
    // binary has no definition).
    unsigned int GetNum() { return mNum; }
    unsigned int GetMaxNum();
    DataBufferTypes GetBufferType(unsigned int idx) { XCORE_ASSERT_MSG(idx < mMax_Num, "ACS Error:: Trying to get a buffertype beyond end of buffer"); return mBufferType[idx]; }
    int GetBufferId(unsigned int idx) { XCORE_ASSERT_MSG(idx < mMax_Num, "ACS Error:: Trying to get a buffertype beyond end of buffer"); return mBufferId[idx]; }

    void CleanUp() { mNum = 0; mCurrMax = 0; }
    void AddEntry(DataBufferTypes type, unsigned int dId)
    {
        XCORE_ASSERT_MSG(mNum + 1 <= mMax_Num, "ACS Error:: Exceeded buffertype buffer limit. Internal Error - See Lisa");
        XCORE_ASSERT_MSG((int)(mNum + 1) >= 0, "ACS Error:: Underflow buffertype buffer limit. Internal Error - See Lisa");
        mBufferId[mNum] = dId;
        mBufferType[mNum] = type;
        mNum++;
    }
    void RemoveLastEntry() { XCORE_ASSERT_MSG((int)(mNum - 1) >= 0, "ACS Error:: Underflow buffertype buffer limit. Internal Error - See Lisa"); mNum--; }
};

/// The data of the animation command system: the dynamic SQT, matrix and n-blend lists, the fixed
/// (registered) SQTs and matrices, and the data locations taken. Ctor and dtor: dataBuf.cpp.
class Data
{
    SQTList *mSqtArray;
    MatrixList *mGlobalMatrices;
    NBlendList *mNBlendList;
    unsigned int mNumBones;
    unsigned int mNumExtBones;
    unsigned int mNumChars;
    SQTList *mFixedSQTs;
    MatrixList *mFixedMatrices;
    BufferTypeList *mSqtBuffList;
    BufferTypeList *mMatrixBuffList;
public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::Data")

    Data(unsigned int nbBones, unsigned int nbExtBones, unsigned int nbChars, unsigned int MaxSQTsPerCharacter,
         unsigned int MaxMatricesPerCharacter, unsigned int MaxNBlendsPerCharacter, ACSMode mode,
         unsigned int MaxFixedSQTs, unsigned int MaxFixedMats);
    ~Data();

    /// Takes the next dynamic SQT buffer and records it with bufferType; -1 when all are taken.
    int GetNextDataLoc(DataBufferTypes bufferType)
    {
        if (mSqtArray->GetNum() >= mSqtArray->GetMaxNum())
            return -1;
        mSqtArray->AddNum(1);
        if (mSqtBuffList != NULL)
            mSqtBuffList->AddEntry(bufferType, mSqtArray->GetNum() - 1);
        return mSqtArray->GetNum() - 1;
    }

    // Index of the last SQT data location taken (-1: none).
    int GetNumInDataBuff() { return mSqtBuffList->GetNum() - 1; }


    // The SQT data locations taken, counted back from the last one: the id (Loc) or the buffer
    // type (BuffType) of the last location (Curr), of the one before it (Prev), or of the one n
    // before the last (PrevN). Each asserts that the location's id is valid (not negative). The
    // id indexes the SQT list of the location's buffer type: GetDataAtLoc(id, type) gives its
    // SQTs. The asserted expressions are spelled as the binary's assert strings have them.

    int GetCurrDataLoc() { XCORE_ASSERT((int)(mSqtBuffList->GetBufferId(mSqtBuffList->GetNum()-1)) >= 0); return mSqtBuffList->GetBufferId(mSqtBuffList->GetNum() - 1); }
    DataBufferTypes GetCurrDataBuffType() { XCORE_ASSERT((int)(mSqtBuffList->GetBufferId(mSqtBuffList->GetNum()-1)) >= 0); return mSqtBuffList->GetBufferType(mSqtBuffList->GetNum() - 1); }
    int GetPrevDataLoc() { XCORE_ASSERT((int)(mSqtBuffList->GetBufferId(mSqtBuffList->GetNum()-2)) >= 0); return mSqtBuffList->GetBufferId(mSqtBuffList->GetNum() - 2); }
    DataBufferTypes GetPrevDataBuffType() { XCORE_ASSERT((int)(mSqtBuffList->GetBufferId(mSqtBuffList->GetNum()-2)) >= 0); return mSqtBuffList->GetBufferType(mSqtBuffList->GetNum() - 2); }
    int GetPrevNDataLoc(int n) { XCORE_ASSERT((int)(mSqtBuffList->GetBufferId(mSqtBuffList->GetNum()-(n+1))) >= 0); return mSqtBuffList->GetBufferId(mSqtBuffList->GetNum() - (n + 1)); }
    DataBufferTypes GetPrevNDataBuffType(int n) { XCORE_ASSERT((int)(mSqtBuffList->GetBufferId(mSqtBuffList->GetNum()-(n+1))) >= 0); return mSqtBuffList->GetBufferType(mSqtBuffList->GetNum() - (n + 1)); }
    /// Gives back the last SQT data location taken; returns the id of the one now last, or -1.
    int RemoveLastDataLoc()
    {
        XCORE_ASSERT(mSqtBuffList->GetNum() > 0);
        if (mSqtBuffList->GetBufferType(mSqtBuffList->GetNum() - 1) != FIXED)
            mSqtArray->AddNum(-1);  // only dynamic locations were taken from mSqtArray
        mSqtBuffList->RemoveLastEntry();
        if (GetNumInDataBuff() >= 0)
            return mSqtBuffList->GetBufferId(mSqtBuffList->GetNum() - 1);
        return -1;
    }

    bool IsDataEmpty() { return mSqtBuffList->GetNum() == 0; }
    void ResetDataBuff() { mSqtArray->CleanUp(); }
    xcore::XVectorPtr<SQTDataInternal> GetDataAtLoc(unsigned int l, DataBufferTypes bufftype)
    {
        return (bufftype == DYNAMIC) ? mSqtArray->GetSQTs(l) : mFixedSQTs->GetSQTs(l);
    }
    /// Like GetNextDataLoc for a matrix buffer, but refusing only once mNum is past mMax_Num.
    int GetNextMLoc(DataBufferTypes bufferType)
    {
        if (mGlobalMatrices->GetNum() > mGlobalMatrices->GetMaxNum())
            return -1;
        mGlobalMatrices->AddNum(1);
        if (mMatrixBuffList != NULL)
            mMatrixBuffList->AddEntry(bufferType, mGlobalMatrices->GetNum() - 1);
        return mGlobalMatrices->GetNum() - 1;
    }


    // Index of the last matrix data location taken (-1: none).
    int GetNumInMBuff() { return mMatrixBuffList->GetNum() - 1; }



    // The matrix data locations taken: the id or the buffer type of the last one (as for the
    // SQTs). RemoveLastMLoc, GetCurrNBlendLoc and RemoveLastNBlendLoc are declared only (the
    // binary has no definitions).

    int GetCurrMLoc() { XCORE_ASSERT((int)(mMatrixBuffList->GetBufferId(mMatrixBuffList->GetNum()-1)) >= 0); return mMatrixBuffList->GetBufferId(mMatrixBuffList->GetNum() - 1); }
    DataBufferTypes GetCurrMBuffType() { XCORE_ASSERT((int)(mMatrixBuffList->GetBufferId(mMatrixBuffList->GetNum()-1)) >= 0); return mMatrixBuffList->GetBufferType(mMatrixBuffList->GetNum() - 1); }

    int RemoveLastMLoc();







    void ResetMBuff() { mGlobalMatrices->CleanUp(); }
    xcore::XVectorPtr<rw::math::vpu::Matrix44> GetMAtLoc(int l, DataBufferTypes bufftype)
    {
        return (bufftype == DYNAMIC) ? mGlobalMatrices->GetMatrices(l) : mFixedMatrices->GetMatrices(l);
    }
    int GetCurrNBlendLoc();
    /// Takes the next n-blend entry; -1 once the list is past full.
    int GetNextNBlendLoc()
    {
        if (mNBlendList->GetNum() > mNBlendList->GetMaxNum())
            return -1;
        mNBlendList->AddNum(1);
        return mNBlendList->GetNum() - 1;
    }

    int RemoveLastNBlendLoc();




    xcore::XVectorPtr<float> GetNBlendCoefsAtLoc(int l) { return mNBlendList->GetNBlendCoefs(l); }
    xcore::XVectorPtr<int> GetNBlendSQTIdsAtLoc(int l) { return mNBlendList->GetNBlendSQTIds(l); }
    void CleanUp()
    {
        if (mSqtArray != NULL)
            mSqtArray->CleanUp();
        if (mGlobalMatrices != NULL)
            mGlobalMatrices->CleanUp();
        if (mNBlendList != NULL)
            mNBlendList->CleanUp();
        CleanUpBufferTypeLists();
    }

    // Empties the data location lists.
    void CleanUpBufferTypeLists()
    {
        if (mSqtBuffList != NULL) mSqtBuffList->CleanUp();
        if (mMatrixBuffList != NULL) mMatrixBuffList->CleanUp();
    }
    // Sets the lists' use back to their most used (and empties the data location lists).
    void SetNumToCurrMax()
    {
        if (mSqtArray != NULL)
            mSqtArray->SetNumToCurrMax();
        if (mGlobalMatrices != NULL)
            mGlobalMatrices->SetNumToCurrMax();
        CleanUpBufferTypeLists();
    }
    void AddToSQTCount(int n) { mSqtArray->AddNum(n); }
    void AddToMatrixCount(int n) { mGlobalMatrices->AddNum(n); }
    void AddToNBlendCount(int n) { mNBlendList->AddNum(n); }

    int GetNumSQTs() { return mSqtArray->GetNum(); }
    int GetNumMats() { return mGlobalMatrices->GetNum(); }
    int GetNumNBlends() { return mNBlendList->GetNum(); }
    int GetNumChars() { return mNumChars; }
    int GetNumBones() { return mNumBones; }
    int GetExtNumBones() { return mNumExtBones; }

    const int GetSQTBufferMaxSize() { return mSqtArray->GetMaxNum(); }
    const int GetMatrixBufferMaxSize() { return mGlobalMatrices->GetMaxNum(); }
    const int GetNBlendBufferMaxSize() { return mNBlendList->GetMaxNum(); }

    // The fixed lists are full by construction: their sizes are also their counts.
    const int GetFixedSQTBufferMaxSize() { return mFixedSQTs->GetMaxNum(); }
    const int GetFixedMatrixBufferMaxSize() { return mFixedMatrices->GetMaxNum(); }
    const int GetNumFixedSQTs() { return mFixedSQTs->GetMaxNum(); }
    const int GetNumFixedMats() { return mFixedMatrices->GetMaxNum(); }
    // Fixed data: RegisterFixed* copy a pose in and return its id; UseFixed*Data take an id as a location.
    unsigned int RegisterFixedSQT(SQTExt *sqt)
    {
        // SQTExt has the layout of SQTDataInternal.
        XCORE_ASSERT_MSG(mFixedSQTs->GetNum() < mFixedSQTs->GetMaxNum(), "ACS Error:: Error registering fixed sqt\n");
        XMemCpy(mFixedSQTs->GetSQTs(mFixedSQTs->GetNum()).GetPtr(), sqt, sizeof(SQTDataInternal) * mNumExtBones);
        mFixedSQTs->AddNum(1);
        return mFixedSQTs->GetNum() - 1;
    }
    unsigned int RegisterFixedMatrix(rw::math::vpu::Matrix44Affine *mat)
    {
        // The bone count is read after the assert, before GetMatrices (as the binary does it).
        XCORE_ASSERT_MSG(mFixedMatrices->GetNum() < mFixedMatrices->GetMaxNum(), "ACS Error:: Error registering fixed matrix\n");
        unsigned int numBones = mNumExtBones;
        XMemCpy(mFixedMatrices->GetMatrices(mFixedMatrices->GetNum()).GetPtr(), mat, sizeof(rw::math::vpu::Matrix44Affine) * numBones);
        mFixedMatrices->AddNum(1);
        return mFixedMatrices->GetNum() - 1;
    }
    void UseFixedSQTData(unsigned int id) { mSqtBuffList->AddEntry(FIXED, id); }
    void UseFixedMatrixData(unsigned int id) { mMatrixBuffList->AddEntry(FIXED, id); }
};

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_DATABUF_H
