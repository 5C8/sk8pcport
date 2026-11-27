// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data buffers of the animation command system: the SQT list (construction, destruction and
/// counting) and the creation and destruction of the system's data lists.

#include "DataBuf.h"

namespace AnimCmdSys {

// The functions sit on the lines they have in the original dataBuf.cpp (#line: the opening brace
// on the PDB's line), so that the asserts pass the binary's __LINE__ values.

/**
  \brief Default constructor: must not be used (asserts), leaves an empty list of one buffer.
*/
#line 19
// 0x8378D878
SQTList::SQTList()
{
    XCORE_ASSERT_MSG(false, "ACS::Error:: This should not be called - See Lisa\n");
    mNum = 0;
    mMax_Num = 1;
    mCurrMax = 0;
}

/**
  \brief Creates a list of s SQT buffers of b bones each.
  \param s          Number of buffers.
  \param b          Bones (SQTs) per buffer.
  \param AllocData  false: allocates neither the buffers nor the list of them.
*/
#line 32
// 0x837A45C8
SQTList::SQTList(unsigned int s, unsigned int b, bool AllocData) : mSqts(NULL), mNum(0), mMax_Num(s), mCurrMax(0)
{
    if (AllocData && s > 0)
    {
        mSqts = (xcore::XVectorPtr<SQTDataInternal> *)Alloc(sizeof(xcore::XVectorPtr<SQTDataInternal>) * s, "AnimCmd::SQTList");
        XCORE_ASSERT(mSqts != 0);
        for (unsigned int i = 0; i < s; i++)
        {
            mSqts[i] = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<SQTDataInternal>(b, "AnimCmd::SQTList");
            AllocationAccounting(sizeof(SQTDataInternal) * b, true);
        }
    }
}

/**
  \brief Frees the SQT buffers and the list of them.
*/
#line 47
// 0x837A4740
SQTList::~SQTList()
{
    if (mSqts != NULL)
    {
        for (unsigned int i = 0; i < mMax_Num; i++)
        {
            XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_Anim).Free(mSqts[i]);
            // Takes off one SQT, not the b the constructor counted.
            AllocationAccounting(sizeof(SQTDataInternal), false);
        }
        Free(mSqts, sizeof(xcore::XVectorPtr<SQTDataInternal>) * mMax_Num, "AnimCmd::SQTList");
    }
}

/**
  \brief Adds n buffers to (or, negative, removes them from) the count in use, and keeps the peak.
  \param n  Buffers taken (positive) or given back (negative).
*/
#line 64
// 0x8378D8E0
void SQTList::AddNum(int n)
{
    XCORE_ASSERT_MSG(n + mNum <= mMax_Num, "ACS Error:: Exceeded SQT buffer limit.  Verify there is a matching sync for each EndCommandSet, or increase the parameters to initialize the ACS");
    XCORE_ASSERT_MSG((int)(n + mNum) >= 0, "ACS Error:: UnderflowSQT buffer limit.  Verify there is a matching sync for each EndCommandSet, or increase the parameters to initialize the ACS");
    mNum += n;
    if (mNum > mCurrMax)
        mCurrMax = mNum;
}

/**
  \brief Debug output of the SQTs (empty in this build).
*/
#line 79
// 0x8378D978
void SQTList::OutputSQTs()
{
}

/**
  \brief Creates the data lists: SQT, matrix and n-blend lists for nbChars characters, the fixed
         SQT and matrix lists, and in IMMEDIATE mode the buffer type lists.
  \param nbBones                  Bones per skeleton (SQTs or matrices per buffer).
  \param nbExtBones               Extra bones per skeleton.
  \param nbChars                  Number of characters.
  \param MaxSQTsPerCharacter      SQT buffers per character.
  \param MaxMatricesPerCharacter  Matrix buffers per character.
  \param MaxNBlendsPerCharacter   N-blend buffers per character.
  \param mode                     How commands run (CMDBUFFERNOEVAL: no dynamic buffers).
  \param MaxFixedSQTs             Number of fixed (registered) SQT buffers.
  \param MaxFixedMats             Number of fixed (registered) matrix buffers.
*/
#line 97
// 0x837A4880
Data::Data(unsigned int nbBones, unsigned int nbExtBones, unsigned int nbChars, unsigned int MaxSQTsPerCharacter,
           unsigned int MaxMatricesPerCharacter, unsigned int MaxNBlendsPerCharacter, ACSMode mode,
           unsigned int MaxFixedSQTs, unsigned int MaxFixedMats)
    : mSqtArray(NULL),
      mGlobalMatrices(NULL),
      mNBlendList(NULL),
      mNumExtBones(nbExtBones),
      mFixedSQTs(NULL),
      mFixedMatrices(NULL),
      mSqtBuffList(NULL),
      mMatrixBuffList(NULL)
{
    mNumBones = nbBones;
    mNumChars = nbChars;
    // The dynamic lists, for every character. Commands that are never evaluated
    // (CMDBUFFERNOEVAL) need the counts only, not the buffers.
    mSqtArray = new SQTList(mNumChars * MaxSQTsPerCharacter, mNumBones, mode != CMDBUFFERNOEVAL);
    XCORE_ASSERT_MSG(mSqtArray != NULL, "ACS Error:: Failed to allocate the internal SQTBuffer");

    mGlobalMatrices = new MatrixList(mNumChars * MaxMatricesPerCharacter, mNumBones,
                                     mode != CMDBUFFERNOEVAL);
    XCORE_ASSERT_MSG(mGlobalMatrices != NULL, "ACS Error:: Failed to allocate the internal MatrixBuffer");

    mNBlendList = new NBlendList(mNumChars * MaxNBlendsPerCharacter,
                                 mode != CMDBUFFERNOEVAL);
    XCORE_ASSERT_MSG(mNBlendList != NULL, "ACS Error:: Failed to allocate the internal NBlendBuffer");

    // The fixed (registered) lists, always allocated.
    mFixedSQTs = new SQTList(MaxFixedSQTs, mNumBones, true);
    XCORE_ASSERT_MSG(mSqtArray != NULL, "ACS Error:: Failed to allocate the internal SQTBuffer");
    // The asserts after the fixed lists test the dynamic list of the same kind again, as the
    // binary does.
    mFixedMatrices = new MatrixList(MaxFixedMats, mNumBones, true);
    XCORE_ASSERT_MSG(mGlobalMatrices != NULL, "ACS Error:: Failed to allocate the internal MatrixBuffer");

    // Immediate mode records which kind of buffer (dynamic or fixed) each data location is.
    if (mode == IMMEDIATE)
    {
        mSqtBuffList = new BufferTypeList(MaxSQTsPerCharacter);
        XCORE_ASSERT_MSG(mSqtBuffList != NULL, "ACS Error:: Failed to allocate the internal SQTBufferTypeList");

        mMatrixBuffList = new BufferTypeList(MaxMatricesPerCharacter);
        XCORE_ASSERT_MSG(mMatrixBuffList != NULL, "ACS Error:: Failed to allocate the internal MatrixBufferTypeList");
    }
}

/**
  \brief Frees all data lists.
*/
#line 144
// 0x837A6FE8
Data::~Data()
{
    delete mGlobalMatrices;
    delete mSqtArray;
    delete mNBlendList;
    delete mFixedSQTs;
    delete mFixedMatrices;
    delete mSqtBuffList;
    delete mMatrixBuffList;
}

} // namespace AnimCmdSys
