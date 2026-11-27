// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The commands of the animation command system: AnimCommandSystem's argument-checked entry points
/// for data commands (extract, set, set by id, replace SQTs, optionally through the data callbacks),
/// fetches and the blend, scale, mirror and pose commands, each recorded into the command buffer
/// (command buffer modes) or run at once (immediate mode), and the data location allocation
/// (GetNextLoc) with its buffer reuse.

#include "animcommandsystemImpl.h"
#include "cmdSys.h"
#include "gbldefs.h"
#include "animcmd/animcommandsystem.h"
#include "source/animlib/cmn/animtools.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"

#include <math.h>
#include <xtl.h>
#include <ppcintrinsics.h>

// The argument checks build the error code (one bit per ACSErrorCode) without branches, on the
// cntlzw instruction, which counts 32 leading zeros for 0 only.
// ACS_IS_ZERO(x): 1 if x is 0, else 0.
#define ACS_IS_ZERO(x) (_CountLeadingZeros((unsigned int)(x)) >> 5)
// ACS_IS_GE(a, b): 1 if a >= b (the difference's sign bit is clear; for values below 2^31).
#define ACS_IS_GE(a, b) ACS_IS_ZERO(((a) - (b)) & 0x80000000)
// ACS_IS_NEGATIVE(x): 1 if the sign bit of x is set.
#define ACS_IS_NEGATIVE(x) ((unsigned int)(x) >> 31)
// The alignment check of the callback data pointers: the complement of cntlzw(ptr & 0xF), of which
// only bit 0 counts in the expressions below (set for an address ending in 0x0, 0x2, 0x3 or
// 0x8-0xF). So with no callback id, a 16-byte aligned pointer is an input error.
#define ACS_ALIGN_TERM(ptr) (~_CountLeadingZeros((unsigned int)(ptr) & 0xF))

// Whether the command cmd sets fixed (registered) data: its output is a fixed buffer, which a
// command taking it as input must not overwrite.
#define ACS_IS_FIXED_DATA(cmd) ((cmd)->GetType() == SETDATA && (cmd)->GetFixedDataId())

namespace AnimCmdSys {

// localpImpl (the AnimCommandSystemImpl) and pDataBuff are the original local names: the binary's
// assert strings use them.

/**
  \brief Extracts the last command's SQT output through the extract SQT callback (see
         ExtractData): ptr is the value the callback gets, CallbackId the callback's id.
*/
// 0x837A1618
void AnimCommandSystem::ExtractSQTViaCallback(void *ptr, unsigned char CallbackId)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ((ACS_ALIGN_TERM(ptr) | ACS_IS_ZERO(ptr)) & ACS_IS_ZERO(CallbackId)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mExtractSQTCallback) | ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: ExtractSQTViaCallback\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->ExtractData(SQTID, ptr, CallbackId);
}

/**
  \brief Extracts the last command's matrix output through the extract matrix callback.
*/
// 0x837A16D0
void AnimCommandSystem::ExtractMatrixViaCallback(void *ptr, unsigned char CallbackId)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ((ACS_ALIGN_TERM(ptr) | ACS_IS_ZERO(ptr)) & ACS_IS_ZERO(CallbackId)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mExtractMatrixCallback) | ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: ExtractMatrixViaCallback\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->ExtractData(MATRIXID, ptr, CallbackId);
}

/**
  \brief Sets an SQT buffer from the data the set SQT callback gives for ptr (see SetData).
*/
// 0x837A59C8
void AnimCommandSystem::SetSQTViaCallback(const void *ptr, unsigned char CallbackId)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ((ACS_ALIGN_TERM(ptr) | ACS_IS_ZERO(ptr)) & ACS_IS_ZERO(CallbackId)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mSetSQTCallback) | ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: SetSQTViaCallback\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->SetData(SQTID, ptr, CallbackId);
}

/**
  \brief Sets a matrix buffer from the data the set matrix callback gives for ptr.
*/
// 0x837A5A80
void AnimCommandSystem::SetMatrixViaCallback(const void *ptr, unsigned char CallbackId)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ((ACS_ALIGN_TERM(ptr) | ACS_IS_ZERO(ptr)) & ACS_IS_ZERO(CallbackId)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mSetMatrixCallback) | ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: SetMatrixViaCallback\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->SetData(MATRIXID, ptr, CallbackId);
}

/**
  \brief Copies the last command's SQT output to ptr (see ExtractData).
*/
// 0x837A1788
void AnimCommandSystem::ExtractSQT(SQTExt *ptr)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ACS_IS_ZERO(ptr) << INPUT_ERROR | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: ExtractSQT\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->ExtractData(SQTID, ptr, 0);
}

/**
  \brief Copies the last command's matrix output to ptr.
*/
// 0x837A1808
void AnimCommandSystem::ExtractMatrix(rw::math::vpu::Matrix44Affine *ptr)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ACS_IS_ZERO(ptr) << INPUT_ERROR | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: ExtractMatrix\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->ExtractData(MATRIXID, ptr, 0);
}

/**
  \brief Sets an SQT buffer from ptr (see SetData).
*/
// 0x837A5B38
void AnimCommandSystem::SetSQT(const SQTExt *ptr)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ACS_IS_ZERO(ptr) << INPUT_ERROR | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: ExtractMatrix\n");  // (sic: the binary's message)
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->SetData(SQTID, ptr, 0);
}

/**
  \brief Sets a matrix buffer from ptr.
*/
// 0x837A5BB8
void AnimCommandSystem::SetMatrix(const rw::math::vpu::Matrix44Affine *ptr)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ACS_IS_ZERO(ptr) << INPUT_ERROR | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: SetMatrix \n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->SetData(MATRIXID, ptr, 0);
}

/**
  \brief Uses the fixed (registered) SQT buffer Id as the next SQT data (see SetDataById).
*/
// 0x837A1888
void AnimCommandSystem::SetSQTById(unsigned int Id)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ACS_IS_GE(Id, (unsigned int)localpImpl->mDataBuff->GetNumFixedSQTs()) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: SetSQTById \n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->SetDataById(SQTID, (const void *)Id, 0);
}

/**
  \brief Uses the fixed (registered) matrix buffer Id as the next matrix data.
*/
// 0x837A1920
void AnimCommandSystem::SetMatrixById(unsigned int Id)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ACS_IS_GE(Id, (unsigned int)localpImpl->mDataBuff->GetNumFixedMats()) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: SetMatrixById \n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->SetDataById(MATRIXID, (const void *)Id, 0);
}

/**
  \brief Uses the fixed SQT buffer whose id the set SQT callback gives for ptr.
*/
// 0x837A19B8
void AnimCommandSystem::SetSQTByIdViaCallback(const void *ptr, unsigned char CallbackId)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ((ACS_ALIGN_TERM(ptr) | ACS_IS_ZERO(ptr)) & ACS_IS_ZERO(CallbackId)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mSetSQTCallback) | ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: SetSQTByIdViaCallback \n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->SetDataById(SQTID, ptr, CallbackId);
}

/**
  \brief Uses the fixed matrix buffer whose id the set matrix callback gives for ptr.
*/
// 0x837A1A70
void AnimCommandSystem::SetMatrixByIdViaCallback(const void *ptr, unsigned char CallbackId)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ((ACS_ALIGN_TERM(ptr) | ACS_IS_ZERO(ptr)) & ACS_IS_ZERO(CallbackId)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mSetMatrixCallback) | ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: SetMatrixByIdViaCallback \n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->SetDataById(MATRIXID, ptr, CallbackId);
}

/**
  \brief Replaces numSQTs SQTs of the last command's output, from bone BoneOffset on, with those
         at ptrtodata (see AnimCommandSystemImpl::ReplaceSQT).
*/
// 0x837A1B28
void AnimCommandSystem::ReplaceSQT(const SQTExt *ptrtodata, unsigned int BoneOffset, unsigned int numSQTs)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    Data *dataBuff = localpImpl->mDataBuff;
    unsigned int error = (ACS_IS_GE(numSQTs, dataBuff->GetExtNumBones() + 1) | ACS_IS_GE(BoneOffset, (unsigned int)dataBuff->GetExtNumBones()) | ACS_IS_ZERO(ptrtodata)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: ReplaceSQT - Input Error ptr= %x, BoneOffset=%d, numSQts = %d, NumBones=%d\n", ptrtodata, BoneOffset, numSQTs, dataBuff->GetExtNumBones());
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->ReplaceSQT(ptrtodata, BoneOffset, numSQTs, 0);
}

/**
  \brief ReplaceSQT with the SQTs the set SQT callback gives for ptrtodata.
*/
// 0x837A1BE8
void AnimCommandSystem::ReplaceSQTViaSetCallback(const void *ptrtodata, unsigned int BoneOffset, unsigned int numSQTs, unsigned char UseCallbackId)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int numBones = localpImpl->mDataBuff->GetExtNumBones();
    unsigned int error = (ACS_IS_GE(numSQTs, numBones + 1) | ACS_IS_GE(BoneOffset, numBones) | ((ACS_ALIGN_TERM(ptrtodata) | ACS_IS_ZERO(ptrtodata)) & ACS_IS_ZERO(UseCallbackId))) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mSetSQTCallback) | ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: ReplaceSQTViaSetCallback\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mErrorCode == 0)
        localpImpl->ReplaceSQT(ptrtodata, BoneOffset, numSQTs, UseCallbackId);
}

/**
  \brief Extracts the output of the last command: records an extract data command, the parent of
         that command, which writes its output to pOut (or to the buffer the extract callback
         UseCallbackId gives for pOut); in immediate mode copies the current data location at once.
*/
// 0x837937C0
void AnimCommandSystemImpl::ExtractData(DataTypes dId, void *pOut, unsigned char UseCallbackId)
{
    if (mMode != IMMEDIATE)
    {
        cmdSys::CommandBuffer *cmdBuff = mCommandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        // Prefetch the next command and graph node.
        cmdSys::CommandNode *nextNode = mCommandSys->GetCmdGraph()->GetCmdNodePtr(mCommandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        // An extract needs a command before it, and room for itself.
        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        unsigned int error = ACS_IS_ZERO(numCmds) << CMD_ERROR | ACS_IS_GE(numCmds, maxCmds) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: Extract data cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        mErrorCode |= error;
        if (mErrorCode == 0)
        {
            int inputCmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            Command *cmd = cmdBuff->GetNextCmd();
            // The input of fixed set data stays a fixed buffer.
            Command *inputCmd = &cmdList[inputCmdId];
            bool inputFixed = ACS_IS_FIXED_DATA(inputCmd);
            SetExtractDataCommand(dId, pOut, mCommandSys->GetOutputViaOutputTable(inputCmdId), inputFixed, cmd, UseCallbackId);
            mCommandSys->AddCurrentCmdAndUpdDependents(1);
        }
    }
    else
    {
        void *out = pOut;
        if (dId == SQTID)
        {
            unsigned int error = ACS_IS_NEGATIVE(mDataBuff->GetNumInDataBuff()) << CMD_ERROR;
            if (error != 0)
                xcore::ConsolePrintFunction("ACS Error:: Extract data  - Immediate\n");
            mErrorCode |= error;
            if (mErrorCode == 0)
            {
                if (UseCallbackId != 0)
                    out = (void *)mExtractSQTCallback(mExtractSQTCallbackUserData, UseCallbackId, (unsigned int)pOut);
                XMemCpy(out, mDataBuff->GetDataAtLoc(mDataBuff->GetCurrDataLoc(), mDataBuff->GetCurrDataBuffType()).GetPtr(), sizeof(SQTDataInternal) * mDataBuff->GetExtNumBones());
            }
        }
        else
        {
            unsigned int error = ACS_IS_NEGATIVE(mDataBuff->GetCurrMLoc()) << CMD_ERROR;
            if (error != 0)
                xcore::ConsolePrintFunction("ACS Error:: Extract data - Immediate\n");
            mErrorCode |= error;
            if (mErrorCode == 0)
            {
                if (UseCallbackId != 0)
                    out = (void *)mExtractMatrixCallback(mExtractMatrixCallbackUserData, UseCallbackId, (unsigned int)pOut);
                XMemCpy(out, mDataBuff->GetMAtLoc(mDataBuff->GetCurrMLoc(), mDataBuff->GetCurrMBuffType()).GetPtr(), sizeof(rw::math::vpu::Matrix44) * mDataBuff->GetExtNumBones());
            }
        }
    }
}

/**
  \brief Sets the next data location from pIn (or from the data the set callback UseCallbackId
         gives for pIn): records a set data command; in immediate mode copies the data at once.
*/
// 0x837A1CD8
void AnimCommandSystemImpl::SetData(DataTypes dId, const void *pIn, unsigned char UseCallbackId)
{
    unsigned int outputLoc = GetNextLoc(dId);
    if (mMode != IMMEDIATE)
    {
        if (dId == SQTID)
            mUsage->NumSetReplaceSQTCmds++;
        else
            mUsage->NumSetMatrixCmds++;

        cmdSys::CommandBuffer *cmdBuff = mCommandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = mCommandSys->GetCmdGraph()->GetCmdNodePtr(mCommandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        // (The binary's third check has a constant operand: it never fails.)
        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        unsigned int error = (ACS_IS_GE(mUsage->NumSetReplaceSQTCmds, mUsage->MaxSetReplaceSQTCmds + 1) | ACS_IS_GE(numCmds, maxCmds) | ACS_IS_ZERO(0x80000000)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: Set data cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        mErrorCode |= error;
        if (mErrorCode == 0)
        {
            SetSetDataCommand(dId, pIn, outputLoc, cmdBuff->GetNextCmd(), UseCallbackId, 0);
            mCommandSys->AddCurrentCmdAndUpdDependents(0);
        }
    }
    else if (mErrorCode == 0)
    {
        const void *in = pIn;
        if (dId == SQTID)
        {
            if (UseCallbackId != 0)
                in = (const void *)mSetSQTCallback(mSetSQTCallbackUserData, UseCallbackId, (unsigned int)pIn);
            XMemCpy(mDataBuff->GetDataAtLoc(outputLoc, DYNAMIC).GetPtr(), in, sizeof(SQTDataInternal) * mDataBuff->GetExtNumBones());
        }
        else
        {
            if (UseCallbackId != 0)
                in = (const void *)mSetMatrixCallback(mSetMatrixCallbackUserData, UseCallbackId, (unsigned int)pIn);
            XMemCpy(mDataBuff->GetMAtLoc(outputLoc, DYNAMIC).GetPtr(), in, sizeof(rw::math::vpu::Matrix44) * mDataBuff->GetExtNumBones());
        }
    }
}

/**
  \brief Uses a fixed (registered) buffer as the next data: Id is its id (or, with the set callback
         UseCallbackId, the value the callback gets for the id). Records a set data command of
         fixed data; in immediate mode takes the buffer as the next data location at once.
*/
// 0x83794158
void AnimCommandSystemImpl::SetDataById(DataTypes dId, const void *Id, unsigned char UseCallbackId)
{
    if (mMode != IMMEDIATE)
    {
        cmdSys::CommandBuffer *cmdBuff = mCommandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = mCommandSys->GetCmdGraph()->GetCmdNodePtr(mCommandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        // Without a callback the id must be one of the registered buffers.
        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        unsigned int error = (((ACS_IS_GE((unsigned int)Id, (unsigned int)mDataBuff->GetNumFixedMats()) & ACS_IS_ZERO(dId - MATRIXID))
                               | (ACS_IS_GE((unsigned int)Id, (unsigned int)mDataBuff->GetNumFixedSQTs()) & ACS_IS_ZERO(dId - SQTID)))
                              & ACS_IS_ZERO(UseCallbackId)) << CMD_ERROR
                           | ACS_IS_GE(numCmds, maxCmds) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: Set data By Id- cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        mErrorCode |= error;
        if (mErrorCode == 0)
        {
            SetSetDataByIdCommand(dId, Id, cmdBuff->GetNextCmd(), UseCallbackId);
            mCommandSys->AddCurrentCmdAndUpdDependents(0);
        }
    }
    else if (mErrorCode == 0)
    {
        unsigned int id = (unsigned int)Id;
        if (dId == SQTID)
        {
            if (UseCallbackId != 0)
                id = mSetSQTCallback(mSetSQTCallbackUserData, UseCallbackId, (unsigned int)Id);
            mDataBuff->UseFixedSQTData(id);
        }
        else
        {
            if (UseCallbackId != 0)
                id = mSetMatrixCallback(mSetMatrixCallbackUserData, UseCallbackId, (unsigned int)Id);
            mDataBuff->UseFixedMatrixData(id);
        }
    }
}

/**
  \brief Takes the next dynamic data location for a command's output. When the SQT buffer is full,
         a reuse buffer command starts a new segment: the outputs of this command block still
         needed (nodes without a parent, except fixed set data) are renumbered to the start of
         the buffer (the reuse buffer job moves them there at evaluation).
  \param dId  SQTID or MATRIXID (matrix buffers are not reused).
  \return     The location (0 after an error).
*/
// 0x837946D0
unsigned int AnimCommandSystemImpl::GetNextLoc(DataTypes dId)
{
    if (mErrorCode != 0)
        return 0;

    int loc = (dId == SQTID) ? mDataBuff->GetNextDataLoc(DYNAMIC) : mDataBuff->GetNextMLoc(DYNAMIC);

    unsigned int error = ACS_IS_GE((unsigned int)mNumReuseBufferCmds, kMaxReuseBufferCmds - 1) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: Buffer Reuses Error - either SQT buffer init just too small or exceed max buffer reuse cmds=%d\n", kMaxReuseBufferCmds);
    mErrorCode |= error;
    if (mErrorCode == 0 && loc < 0)
    {
#line 626
        XCORE_ASSERT_MSG(dId == SQTID, "ACS Internal Error::Reusing buffers on Matrix buffer... not supported yet\n");
#line 628
        XCORE_PRINT("AnimCmd", "ACS ALERT ::: ACS with %d characters and %d bones REUSING DATA BUFFER %d TIMES IN ONE COMMAND SET!!!\n", mDataBuff->GetNumChars(), mDataBuff->GetExtNumBones(), mNumReuseBufferCmds + 1);
        if (mNumReuseBufferCmds > 3)
            xcore::ConsolePrintFunction("ACS ALERT ::: ACS with %d characters and %d bones REUSING DATA BUFFER %d TIMES IN ONE COMMAND SET - Performance Warning!!!\n", mDataBuff->GetNumChars(), mDataBuff->GetExtNumBones(), mNumReuseBufferCmds + 1);
        if (dId == SQTID)
            mDataBuff->ResetDataBuff();
        else
            mDataBuff->ResetMBuff();

        // Renumber the outputs still needed: the k-th goes to location k.
        unsigned int numOutputs = 0;
        cmdSys::CommandGraph *cmdGraph = mCommandSys->GetCmdGraph();
        cmdSys::CommandBuffer *cmdBuff = mCommandSys->GetCmdBuffer();
        unsigned int numNodes = cmdGraph->GetNumNodes();
        for (unsigned int nodeId = mBeginCommandsNodeId + 1; nodeId < numNodes; nodeId++)
        {
            cmdSys::CommandNode *node = cmdGraph->GetCmdNodePtr(nodeId);
            Command *cmd = cmdBuff->GetCommandPtr(node->GetCmdIdx());
            bool fixedData = ACS_IS_FIXED_DATA(cmd);
            if (node->GetParent() < 0 && !fixedData)
                mCommandSys->UpdateOutputTable(node->GetCmdIdx(), numOutputs++);
        }

        error = ACS_IS_GE(numOutputs, (unsigned int)mDataBuff->GetSQTBufferMaxSize() + 1) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: Buffer Reuse Error - either SQT buffer init just too small or exceed max buffer reuse cmds=%d\n", kMaxReuseBufferCmds);
        mErrorCode |= error;
        if (mErrorCode == 0)
        {
            // The renumbered outputs and this command's own.
            mDataBuff->AddToSQTCount(numOutputs + 1);

            // The reuse buffer command takes the output of the command before it, if any.
            bool hasInput = cmdBuff->GetStackTop() > 0;
            Command *cmd = cmdBuff->GetNextCmd();
            if (hasInput)
                SetReuseBufferCommand(dId, mCommandSys->GetOutputViaOutputTable(cmdBuff->PopCmdId()), false, cmd);
            else
                SetReuseBufferCommand(dId, 0, false, cmd);
            mCommandSys->AddCurrentCmdAndUpdDependents(hasInput);
            mNumReuseBufferCmds++;
            return numOutputs;
        }
    }
    return loc;
}

/**
  \brief Replaces numSQTs SQTs of the last command's output, from bone BoneOffset on, with the
         SQTs at ptrtodata (or those the set SQT callback UseCallbackId gives for it). Records a
         set data command for the new SQTs and a replace SQT command that takes both outputs;
         in immediate mode replaces them in the current data location at once.
*/
// 0x83795300
void AnimCommandSystemImpl::ReplaceSQT(const void *ptrtodata, unsigned int BoneOffset, unsigned int numSQTs, unsigned char UseCallbackId)
{
    if (mMode != IMMEDIATE)
    {
        // The set data command and the replace command.
        mUsage->NumSetReplaceSQTCmds += 2;
        cmdSys::CommandBuffer *cmdBuff = mCommandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = mCommandSys->GetCmdGraph()->GetCmdNodePtr(mCommandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        // The replace needs a command before it.
        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        unsigned int error = (ACS_IS_GE(mUsage->NumSetReplaceSQTCmds, mUsage->MaxSetReplaceSQTCmds + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL
                           | ACS_IS_ZERO(numCmds) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: ReplaceSQT - cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        mErrorCode |= error;
        if (mErrorCode == 0)
        {
            unsigned int dataLoc = GetNextLoc(SQTID);
            if (mErrorCode == 0)
            {
                SetSetDataCommand(SQTID, ptrtodata, dataLoc, cmdBuff->GetNextCmd(), UseCallbackId, numSQTs);
                mCommandSys->AddCurrentCmdAndUpdDependents(0);

                // Input 1 is the output of the command before, input 2 the new SQTs. A fixed
                // input 1 is not overwritten: the result then goes to the new SQTs' location.
                unsigned int newSQTsLoc = mCommandSys->GetOutputViaOutputTable(cmdBuff->PopCmdId());
                int inputCmdId = cmdBuff->PopCmdId();
                Command *cmdList = cmdBuff->GetCommandList();
                unsigned int inputLoc = mCommandSys->GetOutputViaOutputTable(inputCmdId);
                Command *inputCmd = &cmdList[inputCmdId];
                bool inputFixed = ACS_IS_FIXED_DATA(inputCmd);
                unsigned int outputLoc = inputFixed ? newSQTsLoc : inputLoc;
                // The SQT count goes in the coefficient field, as a fraction of the most bones.
                SetReplaceSQTCommand(inputLoc, inputFixed, newSQTsLoc, false, BoneOffset, numSQTs * (1.0f / kMaxBonesPerCharacter), outputLoc, cmdBuff->GetNextCmd());
                mCommandSys->AddCurrentCmdAndUpdDependents(2);
            }
        }
    }
    else
    {
        unsigned int error = ACS_IS_NEGATIVE(mDataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::ReplaceSQT - Immediate - data with no previous commands!\n");
        mErrorCode |= error;
        if (mErrorCode == 0)
        {
            int loc = mDataBuff->GetCurrDataLoc();
            DataBufferTypes bufferType = mDataBuff->GetCurrDataBuffType();
            const void *newSQTs = ptrtodata;
            if (UseCallbackId != 0)
                newSQTs = (const void *)mSetSQTCallback(mSetSQTCallbackUserData, UseCallbackId, (unsigned int)ptrtodata);
#line 782
            XCORE_ASSERT_MSG(bufferType != FIXED, "ACS Error:: Trying to replace SQT on previously registered SQT buffer - not currently allowed!\n");
            AnimCore::Anim_Tools::ReplaceSQT(mSkel.pImpl->GetNumBones(), mDataBuff->GetDataAtLoc(loc, bufferType).GetPtr(), (SQTDataInternal *)newSQTs,
                                             bufferType == FIXED, BoneOffset, 0, numSQTs, mDataBuff->GetDataAtLoc(loc, bufferType).GetPtr());
        }
    }
}

/**
  \brief Fetches the pose PoseGUID into a new SQT buffer: records a fetch pose command; in
         immediate mode gets the pose's SQTs from the fetch system at once.
*/
// 0x837A5C38
void AnimCommandSystem::FetchPose(const unsigned int PoseGUID)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::FetchPose \n");
    localpImpl->mErrorCode |= error;

    unsigned int outputLoc = localpImpl->GetNextLoc(SQTID);
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumFetches++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error = (ACS_IS_GE(usage->NumFetches, usage->MaxFetches + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::FetchPose cmdbuffer overflow/underflow numfetches=%d, maxfetches=%d, numCmds=%d MaxCmds=%d\n", usage->NumFetches, usage->MaxFetches, numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            SetFetchPoseCommand(PoseGUID, outputLoc, cmdBuff->GetNextCmd());
            commandSys->AddCurrentCmdAndUpdDependents(0);
        }
    }
    else if (localpImpl->mErrorCode == 0)
    {
        localpImpl->mFetchSysHandle->GetSQTsForPose(PoseGUID, xcore::vector_cast<SQTExt>(localpImpl->mDataBuff->GetDataAtLoc(outputLoc, DYNAMIC)));
    }
}

/**
  \brief Fetches the animation AnimGUID from prevTime to currTime into a new SQT buffer: records
         a fetch command; in immediate mode gets the SQTs from the fetch system at once.
  \param nbLoops      Times the animation looped between the two times (more than 1 is clamped).
  \param blendframes  FETCHBLEND blends frames, FETCHFRAME takes one; ALL_FETCHES uses the
                      system's fetch mode.
*/
// 0x837A6070
void AnimCommandSystem::Fetch(const unsigned int AnimGUID, float prevTime, float currTime, unsigned int nbLoops, ACSFetchMode blendframes)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    // A fetch that loops (currTime before prevTime) stores currTime as the time delta, which
    // must stay below 2 seconds (see FetchCommand::SetCurrTime).
    unsigned int error = (ACS_IS_GE((int)(currTime + 0.5), 2) & (int)AnimFsel(currTime - prevTime, 0.0f, 1.0f)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::Fetch currTime=%f, prevTime = %f\n", currTime, prevTime);
    localpImpl->mErrorCode |= error;

    unsigned int outputLoc = localpImpl->GetNextLoc(SQTID);
    if (blendframes == ALL_FETCHES)
        blendframes = localpImpl->mFetchMode;
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumFetches++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error = (ACS_IS_GE(usage->NumFetches, usage->MaxFetches + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::Fetch cmdbuffer overflow/underflow numfetches=%d, maxfetches=%d, numCmds=%d MaxCmds=%d\n", usage->NumFetches, usage->MaxFetches, numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            SetFetchCommand(AnimGUID, prevTime, currTime, nbLoops, blendframes == FETCHBLEND, outputLoc, cmdBuff->GetNextCmd());
            commandSys->AddCurrentCmdAndUpdDependents(0);
        }
    }
    else if (localpImpl->mErrorCode == 0)
    {
        localpImpl->mFetchSysHandle->GetSQTs(AnimGUID, prevTime, currTime, nbLoops, blendframes == FETCHBLEND, xcore::vector_cast<SQTExt>(localpImpl->mDataBuff->GetDataAtLoc(outputLoc, DYNAMIC)));
    }
}

/**
  \brief Blends the outputs of the last two commands: blendcoef 0 gives the first, 1 the second.
         Records a blend command; in immediate mode blends the last two data locations at once.
*/
// 0x83795F88
void AnimCommandSystem::Blend(float blendcoef)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    // The coefficient must lie in [0, 1], give or take 0.0001.
    unsigned int error = ((int)AnimFsel(1.0001f - blendcoef, 0.0f, 1.0f) | (int)AnimFsel(blendcoef + 0.0001f, 0.0f, 1.0f)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::Blend - coefficients not in range blendcoef = %f\n", blendcoef);
    localpImpl->mErrorCode |= error;
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherSQTNodes++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error = ACS_IS_GE(0, numCmds) << CMD_ERROR
              | (ACS_IS_GE(usage->NumOtherSQTNodes, usage->MaxOtherSQTNodes + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: Blend - cmdbuffer overflow/underflow numOtherSQTCmds=%d, max=%d, numCmds=%d MaxCmds=%d\n", usage->NumOtherSQTNodes, usage->MaxOtherSQTNodes, numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            // Input 1 is the earlier of the two commands.
            int input2CmdId = cmdBuff->PopCmdId();
            int input1CmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            unsigned int input2Loc = commandSys->GetOutputViaOutputTable(input2CmdId);
            unsigned int input1Loc = commandSys->GetOutputViaOutputTable(input1CmdId);
            Command *input1Cmd = &cmdList[input1CmdId];
            bool input1Fixed = ACS_IS_FIXED_DATA(input1Cmd);
            Command *input2Cmd = &cmdList[input2CmdId];
            bool input2Fixed = ACS_IS_FIXED_DATA(input2Cmd);
            // The result overwrites a dynamic input (input 1 first); two fixed inputs take a new
            // location.
            unsigned int outputLoc;
            if (input1Fixed)
                outputLoc = input2Fixed ? localpImpl->GetNextLoc(SQTID) : input2Loc;
            else
                outputLoc = input1Loc;
            if (localpImpl->mErrorCode == 0)
            {
                Command *cmd = cmdBuff->GetNextCmd();
                SetBlendCommand(input1Loc, input1Fixed, input2Loc, input2Fixed, blendcoef, outputLoc, cmd);
#line 1016
                XCORE_ASSERT_MSG(fabsf(cmd->GetInputCoef() - blendcoef) < 1.0f / BlendCoefPrecision, "ACS Internal Error:: Blend Precision -  The blendcoefficient is loosing more precision than expected - please see Lisa\n");
                localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(2);
            }
        }
    }
    else
    {
        // Input 1 is the location before the last one.
        Data *dataBuff = localpImpl->mDataBuff;
        error = ACS_IS_GE(0, dataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: Blend -Immediate \n");
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            int input2Loc = dataBuff->GetCurrDataLoc();
            DataBufferTypes input2Type = dataBuff->GetCurrDataBuffType();
            int input1Loc = dataBuff->GetPrevDataLoc();
            DataBufferTypes input1Type = dataBuff->GetPrevDataBuffType();
            // (Unlike the command buffer path, a fixed input 1 sends the result to input 1's
            // location here, and a dynamic one to input 2's.)
            unsigned int outputLoc;
            if (input1Type == FIXED)
                outputLoc = (input2Type == FIXED) ? localpImpl->GetNextLoc(SQTID) : input1Loc;
            else
                outputLoc = input2Loc;
            if (localpImpl->mErrorCode == 0)
            {
                Data *data = localpImpl->mDataBuff;
                AnimCore::Anim_Tools::Blend(localpImpl->mSkel.pImpl->GetNumBones(), data->GetDataAtLoc(input1Loc, input1Type).GetPtr(), data->GetDataAtLoc(input2Loc, input2Type).GetPtr(),
                                            blendcoef, data->GetDataAtLoc(outputLoc, DYNAMIC).GetPtr());
            }
            localpImpl->mDataBuff->RemoveLastDataLoc();
        }
    }
}

/**
  \brief Blends the outputs of the last nDim commands with the nDim coefficients at blendCoef
         (each in [0, 1], together summing to 1). Records an n-blend command, whose coefficients
         and input locations go to an n-blend list entry; in immediate mode blends the last nDim
         data locations at once.
*/
// 0x83796BF8
void AnimCommandSystem::NBlend(float *blendCoef, unsigned int nDim)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_GE(nDim, kMaxNBlendDims) | ACS_IS_NEGATIVE(nDim)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: NBlend input error nDim not in range nDim=%d\n", nDim);
    localpImpl->mErrorCode |= error;

    // Each coefficient must lie in [0, 1], and their sum be 1, give or take 0.0001.
    float sum = 0.0f;
    for (unsigned int i = 0; i < nDim; i++)
    {
        unsigned int coefError = ((int)AnimFsel(blendCoef[i] + 0.0001f, 0.0f, 1.0f) | (int)AnimFsel(1.0001f - blendCoef[i], 0.0f, 1.0f)) << INPUT_ERROR;
        if (coefError != 0)
            xcore::ConsolePrintFunction("ACS Error:: NBlend - Coefficient %d not between 0 and 1\n", i);
        localpImpl->mErrorCode |= coefError;
        sum += blendCoef[i];
    }
    error = ((int)AnimFsel(sum + 0.0001f - 1.0f, 0.0f, 1.0f) | (int)AnimFsel(1.0001f - sum, 0.0f, 1.0f)) << INPUT_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error:: NBlend - belndcoefs do not sum to 1, sum = %0.4f", sum);
    localpImpl->mErrorCode |= error;

    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherSQTNodes++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        // One command for each input before this one.
        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error = ACS_IS_GE(nDim, numCmds + 1) << CMD_ERROR
              | (ACS_IS_GE(usage->NumOtherSQTNodes, usage->MaxOtherSQTNodes + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: NBlend - cmdbuffer overflow/underflow NumCmds=%d, Max=%d\n", numCmds, maxCmds);
        Data *dataBuff = localpImpl->mDataBuff;
        localpImpl->mErrorCode |= error;

        int nblendLoc = dataBuff->GetNextNBlendLoc();
        error = ACS_IS_NEGATIVE(nblendLoc) << NBLENDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: NBlend buffer Full - adjust initialization params to ACS\n");
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            XMemCpy(dataBuff->GetNBlendCoefsAtLoc(nblendLoc).GetPtr(), blendCoef, sizeof(float) * nDim);

            // The input locations, in input order (the stack gives the last input first); fixed
            // ones are flagged. The result overwrites the first dynamic input after input 0, or
            // takes a new location.
            int *sqtIds = dataBuff->GetNBlendSQTIdsAtLoc(nblendLoc).GetPtr();
            int firstDynamic = -1;
            for (unsigned int i = 0; i < nDim; i++)
            {
                int inputIdx = nDim - 1 - i;
                int inputCmdId = cmdBuff->PopCmdId();
                Command *cmdList = cmdBuff->GetCommandList();
                unsigned int inputLoc = commandSys->GetOutputViaOutputTable(inputCmdId);
                Command *inputCmd = &cmdList[inputCmdId];
                bool inputFixed = ACS_IS_FIXED_DATA(inputCmd);
                if (!inputFixed)
                    firstDynamic = inputIdx;
                sqtIds[inputIdx] = (inputFixed ? ACS_NBLEND_FIXED_SQT : 0) | inputLoc;
            }
            unsigned int outputLoc;
            if (firstDynamic > 0)
                outputLoc = sqtIds[firstDynamic];
            else
                outputLoc = localpImpl->GetNextLoc(SQTID);

            if (localpImpl->mErrorCode == 0)
            {
                SetNBlendCommand(nblendLoc, nDim, outputLoc, cmdBuff->GetNextCmd());
                localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(nDim);
            }
        }
    }
    else
    {
        Data *dataBuff = localpImpl->mDataBuff;
        int numLocs = dataBuff->GetNumInDataBuff() + 1;
        error = ACS_IS_GE(nDim, numLocs + 1) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: NBlend -Immediate \n");
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            // Input i is the location nDim - 1 - i before the last; the result goes to input 0's.
            int outputLoc = dataBuff->GetPrevNDataLoc(nDim - 1);
            for (unsigned int i = 0; i < nDim; i++)
            {
                Data *data = localpImpl->mDataBuff;
                int n = nDim - 1 - i;
#line 1191
                XCORE_ASSERT_MSG(data->GetPrevNDataBuffType(n) == DYNAMIC, "ACS::ERROR - Trying to nBlend a registered SQT - Not currently supported\n");
                localpImpl->mNBlendSQTPtrs[i] = data->GetDataAtLoc(data->GetPrevNDataLoc(n), data->GetPrevNDataBuffType(n));
            }
            Data *data = localpImpl->mDataBuff;
            AnimCore::Anim_Tools::NBlend(localpImpl->mSkel.pImpl->GetNumBones(), (SQTDataInternal **)localpImpl->mNBlendSQTPtrs, blendCoef, nDim,
                                         data->GetDataAtLoc(outputLoc, data->GetPrevNDataBuffType(nDim - 1)).GetPtr());
            for (unsigned int i = 0; i < nDim - 1; i++)
                data->RemoveLastDataLoc();
        }
    }
}

/**
  \brief Blends the outputs of the last two commands bone by bone: each bone's coefficient is the
         w of its translation in the channel operand (the first or the second input), times
         coefmultiplier. Records a channel blend command; in immediate mode blends the last two
         data locations at once.
*/
// 0x837A2250
void AnimCommandSystem::ChannelBlend(float coefmultiplier, bool channelFromFirstOperand)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = ((int)AnimFsel(1.0f - coefmultiplier, 0.0f, 1.0f) | (int)AnimFsel(coefmultiplier, 0.0f, 1.0f)) << INPUT_ERROR
                       | (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::ChannelBlend \n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherSQTNodes++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        // (The input error is reported again here.)
        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error |= ACS_IS_GE(1, numCmds) << CMD_ERROR
               | (ACS_IS_GE(usage->NumOtherSQTNodes, usage->MaxOtherSQTNodes + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::ChannelBlend - cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            // Inputs and output location as for Blend.
            int input2CmdId = cmdBuff->PopCmdId();
            int input1CmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            unsigned int input2Loc = commandSys->GetOutputViaOutputTable(input2CmdId);
            unsigned int input1Loc = commandSys->GetOutputViaOutputTable(input1CmdId);
            Command *input1Cmd = &cmdList[input1CmdId];
            bool input1Fixed = ACS_IS_FIXED_DATA(input1Cmd);
            Command *input2Cmd = &cmdList[input2CmdId];
            bool input2Fixed = ACS_IS_FIXED_DATA(input2Cmd);
            unsigned int outputLoc;
            if (input1Fixed)
                outputLoc = input2Fixed ? localpImpl->GetNextLoc(SQTID) : input2Loc;
            else
                outputLoc = input1Loc;
            if (localpImpl->mErrorCode == 0)
            {
                SetChannelBlendCommand(input1Loc, input1Fixed, input2Loc, input2Fixed, coefmultiplier, channelFromFirstOperand, outputLoc, cmdBuff->GetNextCmd());
                localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(2);
            }
        }
    }
    else
    {
        Data *dataBuff = localpImpl->mDataBuff;
        error = ACS_IS_GE(0, dataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::ChannelBlend -Immediate \n");
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            int input2Loc = dataBuff->GetCurrDataLoc();
            DataBufferTypes input2Type = dataBuff->GetCurrDataBuffType();
            int input1Loc = dataBuff->GetPrevDataLoc();
            DataBufferTypes input1Type = dataBuff->GetPrevDataBuffType();

            // The channel coefficients must lie in [0, 1], give or take 0.0001. (The channel
            // operand is looked up with input 1's buffer type either way.)
            SQTDataInternal *channelSQTs = (channelFromFirstOperand ? dataBuff->GetDataAtLoc(input1Loc, input1Type) : dataBuff->GetDataAtLoc(input2Loc, input1Type)).GetPtr();
            for (int bone = 0; bone < localpImpl->mSkel.pImpl->GetNumBones(); bone++)
            {
#line 1306
                XCORE_ASSERT_MSG(channelSQTs[bone].mTrans.GetW() >= -0.0001f && channelSQTs[bone].mTrans.GetW() <= 1.0001f, "ACS Error:: - Channel blendCoef for bone %d not between 0 and 1 is %0.4f", bone, (float)channelSQTs[bone].mTrans.GetW());
            }
            unsigned int channelError = 0;
            channelSQTs = (channelFromFirstOperand ? dataBuff->GetDataAtLoc(input1Loc, input1Type) : dataBuff->GetDataAtLoc(input2Loc, input1Type)).GetPtr();
            for (int bone = 0; bone < localpImpl->mSkel.pImpl->GetNumBones(); bone++)
            {
                channelError |= (ACS_IS_GE((int)((float)channelSQTs[bone].mTrans.GetW() - 1.0f + 0.5001f), 1)
                                 | ACS_IS_NEGATIVE((int)((float)channelSQTs[bone].mTrans.GetW() + 0.0001f - 0.5f))) << CMD_ERROR;
                // (The message has two %f but gets one argument.)
                if (channelError != 0)
                    xcore::ConsolePrintFunction("ACS Error::ChannelBlend - Immediate - Channel coefficients not between - %f and 1+%f\n", 0.0001f);
            }
            localpImpl->mErrorCode |= channelError;

            // Output location as for Blend in immediate mode.
            unsigned int outputLoc;
            if (input1Type == FIXED)
                outputLoc = (input2Type == FIXED) ? localpImpl->GetNextLoc(SQTID) : input1Loc;
            else
                outputLoc = input2Loc;
            if (localpImpl->mErrorCode == 0)
            {
                Data *data = localpImpl->mDataBuff;
                AnimCore::Anim_Tools::ChannelBlend(localpImpl->mSkel.pImpl->GetNumBones(), data->GetDataAtLoc(input1Loc, input1Type).GetPtr(), data->GetDataAtLoc(input2Loc, input2Type).GetPtr(),
                                                   coefmultiplier, channelFromFirstOperand, data->GetDataAtLoc(outputLoc, DYNAMIC).GetPtr());
                data->RemoveLastDataLoc();
            }
        }
    }
}

/**
  \brief Adds the outputs of the last two commands (see Anim_Tools::AddSQT). Records an add SQT
         command; in immediate mode adds the last two data locations at once.
*/
// 0x837A30F0
void AnimCommandSystem::AddSQT(bool ChannelFromFirstOperand)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::AddSQT\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherSQTNodes++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error |= ACS_IS_GE(1, numCmds) << CMD_ERROR
               | (ACS_IS_GE(usage->NumOtherSQTNodes, usage->MaxOtherSQTNodes + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::AddSQT- cmdbuffer overflow/underflow numothersqtcmds=%d, max=%d, numCmds=%d MaxCmds=%d\n", usage->NumOtherSQTNodes, usage->MaxOtherSQTNodes, numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            // Inputs and output location as for Blend.
            int input2CmdId = cmdBuff->PopCmdId();
            int input1CmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            unsigned int input2Loc = commandSys->GetOutputViaOutputTable(input2CmdId);
            unsigned int input1Loc = commandSys->GetOutputViaOutputTable(input1CmdId);
            Command *input1Cmd = &cmdList[input1CmdId];
            bool input1Fixed = ACS_IS_FIXED_DATA(input1Cmd);
            Command *input2Cmd = &cmdList[input2CmdId];
            bool input2Fixed = ACS_IS_FIXED_DATA(input2Cmd);
            unsigned int outputLoc;
            if (input1Fixed)
                outputLoc = input2Fixed ? localpImpl->GetNextLoc(SQTID) : input2Loc;
            else
                outputLoc = input1Loc;
            if (localpImpl->mErrorCode == 0)
            {
                // (The binary tests the inputs for fixed data again here.)
                Command *cmd = cmdBuff->GetNextCmd();
                SetAddSQTCommand(input1Loc, ACS_IS_FIXED_DATA(input1Cmd), input2Loc, ACS_IS_FIXED_DATA(input2Cmd), ChannelFromFirstOperand, outputLoc, cmd);
                localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(2);
            }
        }
    }
    else
    {
        Data *dataBuff = localpImpl->mDataBuff;
        error = ACS_IS_GE(0, dataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::AddSQT  -Immediate \n");
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            int input2Loc = dataBuff->GetCurrDataLoc();
            int input1Loc = dataBuff->GetPrevDataLoc();
            DataBufferTypes input2Type = dataBuff->GetCurrDataBuffType();
            DataBufferTypes input1Type = dataBuff->GetPrevDataBuffType();
            unsigned int outputLoc;
            if (input1Type == FIXED)
                outputLoc = (input2Type == FIXED) ? localpImpl->GetNextLoc(SQTID) : input2Loc;
            else
                outputLoc = input1Loc;
            if (localpImpl->mErrorCode == 0)
            {
                Data *data = localpImpl->mDataBuff;
                AnimCore::Anim_Tools::AddSQT(localpImpl->mSkel.pImpl->GetNumBones(), data->GetDataAtLoc(input1Loc, input1Type).GetPtr(), data->GetDataAtLoc(input2Loc, input2Type).GetPtr(),
                                             data->GetDataAtLoc(outputLoc, DYNAMIC).GetPtr(), ChannelFromFirstOperand);
                data->RemoveLastDataLoc();
            }
        }
    }
}

/**
  \brief Scales the last command's output by ScaleFactor, from bone ScaleFromRootBoneId down
         (see Anim_Tools::UniformScaleSQT). Records a uniform scale command; in immediate mode
         scales the current data location at once.
*/
// 0x83797DB8
void AnimCommandSystem::UniformScale(float ScaleFactor, bool ScaleTrajectory, unsigned int ScaleFromRootBoneId)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::Uniform Scale\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherSQTNodes++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error |= ACS_IS_ZERO(numCmds) << CMD_ERROR
               | (ACS_IS_GE(usage->NumOtherSQTNodes, usage->MaxOtherSQTNodes + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: UniformScale - cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            // The result overwrites the input, unless it is fixed.
            int inputCmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            unsigned int inputLoc = commandSys->GetOutputViaOutputTable(inputCmdId);
            Command *inputCmd = &cmdList[inputCmdId];
            bool inputFixed = ACS_IS_FIXED_DATA(inputCmd);
            unsigned int outputLoc = !inputFixed ? inputLoc : localpImpl->GetNextLoc(SQTID);
            if (localpImpl->mErrorCode == 0)
            {
                SetScaleCommand(inputLoc, inputFixed, outputLoc, ScaleFactor, ScaleTrajectory, ScaleFromRootBoneId, cmdBuff->GetNextCmd());
                localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(1);
            }
        }
    }
    else
    {
        Data *dataBuff = localpImpl->mDataBuff;
        DataBufferTypes bufferType = dataBuff->GetCurrDataBuffType();
        error = ACS_IS_NEGATIVE(dataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::UniformScale -Immediate \n");
        localpImpl->mErrorCode |= error;
        // (The input is then read from the output location, with the input's buffer type.)
        int outputLoc = (bufferType == FIXED) ? localpImpl->GetNextLoc(SQTID) : dataBuff->GetCurrDataLoc();
        if (localpImpl->mErrorCode == 0)
        {
            Data *data = localpImpl->mDataBuff;
            SkelImpl *skel = localpImpl->mSkel.pImpl;
            AnimCore::Anim_Tools::UniformScaleSQT(skel->GetNumBones(), skel->GetAllParents(), skel->GetTrajectoryNode(), data->GetDataAtLoc(outputLoc, bufferType).GetPtr(),
                                                  ScaleFactor, ScaleTrajectory, ScaleFromRootBoneId, data->GetDataAtLoc(outputLoc, DYNAMIC).GetPtr());
        }
    }
}

/**
  \brief Mirrors the last command's output (see Anim_Tools::Mirror). Records a mirror command; in
         immediate mode mirrors the current data location at once.
*/
// 0x837A3C40
void AnimCommandSystem::Mirror(TrajectoryUse MirrorTrajectoryUse)
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::Mirror \n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherSQTNodes++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error |= ACS_IS_ZERO(numCmds) << CMD_ERROR
               | (ACS_IS_GE(usage->NumOtherSQTNodes, usage->MaxOtherSQTNodes + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error:: Mirror - cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            // The result overwrites the input, unless it is fixed.
            int inputCmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            unsigned int inputLoc = commandSys->GetOutputViaOutputTable(inputCmdId);
            Command *inputCmd = &cmdList[inputCmdId];
            bool inputFixed = ACS_IS_FIXED_DATA(inputCmd);
            unsigned int outputLoc = !inputFixed ? inputLoc : localpImpl->GetNextLoc(SQTID);
            if (localpImpl->mErrorCode == 0)
            {
                SetMirrorCommand(inputLoc, inputFixed, MirrorTrajectoryUse, outputLoc, cmdBuff->GetNextCmd());
                localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(1);
            }
        }
    }
    else
    {
        Data *dataBuff = localpImpl->mDataBuff;
        DataBufferTypes bufferType = dataBuff->GetCurrDataBuffType();
        error = ACS_IS_NEGATIVE(dataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::Mirror -Immediate \n");
        localpImpl->mErrorCode |= error;
        // (The input is then read from the output location, with the input's buffer type.)
        int outputLoc = (bufferType == FIXED) ? localpImpl->GetNextLoc(SQTID) : dataBuff->GetCurrDataLoc();
        if (localpImpl->mErrorCode == 0)
        {
            Data *data = localpImpl->mDataBuff;
            SkelImpl *skel = localpImpl->mSkel.pImpl;
            // The bone list holds each bone's parent, then each bone's mirror bone.
            AnimCore::Anim_Tools::Mirror(skel->GetNumBones(), skel->GetAllParents(), data->GetDataAtLoc(outputLoc, bufferType).GetPtr(), data->GetDataAtLoc(outputLoc, DYNAMIC).GetPtr(), MirrorTrajectoryUse);
        }
    }
}

/**
  \brief Converts the last command's SQT output to local matrices in a new matrix buffer.
         Records an SQT to local command; in immediate mode converts the current data location
         at once.
*/
// 0x837985C0
void AnimCommandSystem::SQTtoLocal()
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::SQTToLocal\n");
    Data *pDataBuff = localpImpl->mDataBuff;
    localpImpl->mErrorCode |= error;

    unsigned int outputLoc = localpImpl->GetNextLoc(MATRIXID);
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherMatrixCommands++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error |= ACS_IS_ZERO(numCmds) << CMD_ERROR
               | (ACS_IS_GE(usage->NumOtherMatrixCommands, usage->MaxOtherMatrixCommands + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::SQTtoLocal - cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            int inputCmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            Command *inputCmd = &cmdList[inputCmdId];
            Command *cmd = cmdBuff->GetNextCmd();
            SetSQTtoLocalCommand(commandSys->GetOutputViaOutputTable(inputCmdId), ACS_IS_FIXED_DATA(inputCmd), outputLoc, cmd);
            localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(1);
        }
    }
    else
    {
        error = ACS_IS_NEGATIVE(localpImpl->mDataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::SQTtoLocal -Immediate \n");
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            int loc = pDataBuff->GetCurrDataLoc();
            SQTDataInternal *sqts = pDataBuff->GetDataAtLoc(loc, pDataBuff->GetCurrDataBuffType()).GetPtr();
            AnimCore::Anim_Tools::SQTtoLocal(localpImpl->mSkel.pImpl->GetNumBones(), pDataBuff->GetMAtLoc(outputLoc, DYNAMIC).GetPtr(), sqts);
            pDataBuff->RemoveLastDataLoc();
#line 1726
            XCORE_ASSERT(pDataBuff->IsDataEmpty());
        }
    }
}

/**
  \brief Converts the last command's local matrices to global (model space) matrices. Records a
         local to global command; in immediate mode converts the current matrix location at once.
*/
// 0x83798DD8
void AnimCommandSystem::LocaltoGlobal()
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::LocaltoGlobal\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherMatrixCommands++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error |= ACS_IS_ZERO(numCmds) << CMD_ERROR
               | (ACS_IS_GE(usage->NumOtherMatrixCommands, usage->MaxOtherMatrixCommands + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::LocaltoGlobal - cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            // The input location is taken from the input command itself (not the output table).
            // The result overwrites the input, unless it is fixed.
            Command *inputCmd = cmdBuff->GetCommandPtr(cmdBuff->PopCmdId());
            bool inputFixed = ACS_IS_FIXED_DATA(inputCmd);
            unsigned int inputLoc = inputCmd->GetOutput();
            unsigned int outputLoc = !inputFixed ? inputLoc : localpImpl->GetNextLoc(MATRIXID);
            if (localpImpl->mErrorCode == 0)
            {
                SetLocaltoGlobalCommand(inputLoc, inputFixed, outputLoc, cmdBuff->GetNextCmd());
                localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(1);
            }
        }
    }
    else
    {
        // (The check counts the SQT locations, not the matrix ones.)
        Data *dataBuff = localpImpl->mDataBuff;
        DataBufferTypes bufferType = dataBuff->GetCurrMBuffType();
        error = ACS_IS_NEGATIVE(dataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::LocaltoGlobal-Immediate \n");
        localpImpl->mErrorCode |= error;
        int inputLoc = dataBuff->GetCurrMLoc();
        int outputLoc = (bufferType == FIXED) ? localpImpl->GetNextLoc(MATRIXID) : inputLoc;
        if (localpImpl->mErrorCode == 0)
        {
            Data *data = localpImpl->mDataBuff;
            SkelImpl *skel = localpImpl->mSkel.pImpl;
            AnimCore::Anim_Tools::LocaltoGlobal(skel->GetNumBones(), skel->GetAllParents(), skel->GetTrajectoryNode(), data->GetMAtLoc(inputLoc, bufferType).GetPtr(), data->GetMAtLoc(outputLoc, DYNAMIC).GetPtr());
        }
    }
}

/**
  \brief Converts the last command's SQT output to global matrices in a new matrix buffer.
         Records a pose command; in immediate mode converts the current data location at once.
*/
// 0x837995D0
void AnimCommandSystem::Pose()
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::Pose\n");
    localpImpl->mErrorCode |= error;

    unsigned int outputLoc = localpImpl->GetNextLoc(MATRIXID);
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherMatrixCommands++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error |= ACS_IS_ZERO(numCmds) << CMD_ERROR
               | (ACS_IS_GE(usage->NumOtherMatrixCommands, usage->MaxOtherMatrixCommands + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        // (The message has four %d but gets two arguments.)
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::Pose - cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d, NumMatrixCmds=%d, MaxMatrixCmds=%d\n", numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            int inputCmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            Command *inputCmd = &cmdList[inputCmdId];
            Command *cmd = cmdBuff->GetNextCmd();
            SetPoseCommand(commandSys->GetOutputViaOutputTable(inputCmdId), ACS_IS_FIXED_DATA(inputCmd), outputLoc, cmd);
            localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(1);
        }
    }
    else
    {
        Data *dataBuff = localpImpl->mDataBuff;
        error = ACS_IS_NEGATIVE(dataBuff->GetNumInDataBuff()) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::Pose-Immediate \n");
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            int loc = dataBuff->GetCurrDataLoc();
            SQTDataInternal *sqts = dataBuff->GetDataAtLoc(loc, dataBuff->GetCurrDataBuffType()).GetPtr();
            SkelImpl *skel = localpImpl->mSkel.pImpl;
            AnimCore::Anim_Tools::Pose(skel->GetNumBones(), skel->GetAllParents(), skel->GetTrajectoryNode(), dataBuff->GetMAtLoc(outputLoc, DYNAMIC).GetPtr(), sqts);
            dataBuff->RemoveLastDataLoc();
#line 1886
            XCORE_ASSERT(localpImpl->mDataBuff->IsDataEmpty());
        }
    }
}

/**
  \brief Converts the SQT output of the command before the last to global matrices, multiplied
         by the matrices of the last command's output (see Anim_Tools::PoseWithMatMult). Records
         a pose with matrix multiply command; in immediate mode converts the current data and
         matrix locations at once.
*/
// 0x83799DE8
void AnimCommandSystem::PoseWithMatMult()
{
    AnimCommandSystemImpl *localpImpl = pImpl;
    unsigned int error = (ACS_IS_ZERO(localpImpl->mInCommands) | ACS_IS_ZERO(localpImpl->mInCommandSet)) << CMD_ERROR;
    if (error != 0)
        xcore::ConsolePrintFunction("ACS Error::PoseWithMatMult\n");
    localpImpl->mErrorCode |= error;
    if (localpImpl->mMode != IMMEDIATE)
    {
        UsageMonitor *usage = localpImpl->mUsage;
        cmdSys::CommandSystem *commandSys = localpImpl->mCommandSys;
        usage->NumOtherMatrixCommands++;
        cmdSys::CommandBuffer *cmdBuff = commandSys->GetCmdBuffer();
        unsigned int numCmds = cmdBuff->GetNumCmds();
        cmdSys::CommandNode *nextNode = commandSys->GetCmdGraph()->GetCmdNodePtr(commandSys->GetNumNodes());
        __dcbt(0, cmdBuff->GetCommandPtr(numCmds));
        __dcbt(0, nextNode);
        __dcbt(128, nextNode);

        unsigned int maxCmds = cmdBuff->GetMaxNumCmds();
        error |= ACS_IS_GE(1, numCmds) << CMD_ERROR
               | (ACS_IS_GE(usage->NumOtherMatrixCommands, usage->MaxOtherMatrixCommands + 1) | ACS_IS_GE(numCmds, maxCmds)) << CMDBUFFER_FULL;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::PoseWithMatMult - cmdbuffer overflow/underflow numCmds=%d MaxCmds=%d\n", numCmds, maxCmds);
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            // The last command gives the matrices (its location is taken from the command
            // itself), the one before it the SQTs. The result overwrites the matrices, unless
            // they are fixed.
            int matCmdId = cmdBuff->PopCmdId();
            int poseCmdId = cmdBuff->PopCmdId();
            Command *cmdList = cmdBuff->GetCommandList();
            Command *matCmd = &cmdList[matCmdId];
            bool matFixed = ACS_IS_FIXED_DATA(matCmd);
            Command *poseCmd = &cmdList[poseCmdId];
            bool poseFixed = ACS_IS_FIXED_DATA(poseCmd);
            unsigned int matLoc = matCmd->GetOutput();
            unsigned int poseLoc = commandSys->GetOutputViaOutputTable(poseCmdId);
            unsigned int outputLoc = !matFixed ? matLoc : localpImpl->GetNextLoc(MATRIXID);
            if (localpImpl->mErrorCode == 0)
            {
                SetPoseWithMatMultCommand(poseLoc, poseFixed, matLoc, matFixed, outputLoc, cmdBuff->GetNextCmd());
                localpImpl->mCommandSys->AddCurrentCmdAndUpdDependents(2);
            }
        }
    }
    else
    {
        Data *dataBuff = localpImpl->mDataBuff;
        error = (ACS_IS_NEGATIVE(dataBuff->GetNumInMBuff()) | ACS_IS_NEGATIVE(dataBuff->GetNumInDataBuff())) << CMD_ERROR;
        if (error != 0)
            xcore::ConsolePrintFunction("ACS Error::PoseWithMatMult - Immediate \n");
        localpImpl->mErrorCode |= error;
        if (localpImpl->mErrorCode == 0)
        {
            int poseLoc = dataBuff->GetCurrDataLoc();
            DataBufferTypes poseType = dataBuff->GetCurrDataBuffType();
            int matLoc = dataBuff->GetCurrMLoc();
            DataBufferTypes matType = dataBuff->GetCurrMBuffType();
            int outputLoc = (matType == FIXED) ? localpImpl->GetNextLoc(MATRIXID) : matLoc;
            if (localpImpl->mErrorCode == 0)
            {
                // (The output location is looked up with the matrices' buffer type.)
                Data *data = localpImpl->mDataBuff;
                SkelImpl *skel = localpImpl->mSkel.pImpl;
                AnimCore::Anim_Tools::PoseWithMatMult(skel->GetNumBones(), skel->GetAllParents(), skel->GetTrajectoryNode(), data->GetMAtLoc(outputLoc, matType).GetPtr(),
                                                      data->GetDataAtLoc(poseLoc, poseType).GetPtr(), data->GetMAtLoc(matLoc, matType).GetPtr(), localpImpl->workBuffer->GetPtr());
                data->RemoveLastDataLoc();
#line 1984
                XCORE_ASSERT(localpImpl->mDataBuff->IsDataEmpty());
            }
        }
    }
}

} // namespace AnimCmdSys
