// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The action interpreter of Apt: the ActionScript byte code opcodes (Actions), the kinds of
/// action (AptActionType) and AptActionInterpreter, which runs action streams on its value stack.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\_aptactions.h) and the Apt 3.02.02 _AptActions.h. It holds the
/// declarations the rebuilt sources need so far; the opcode operand structures (AptAction_*), the
/// saved input records and the input macros of _AptActions.h are still to be added (with
/// AptActionInterpreter.cpp).

#ifndef APT__APTACTIONS_H
#define APT__APTACTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "_AptValue.h"
#include "_aptvalueptrstack.h"
#include "_aptbaseptrstack.h"
#include "_aptdebugstack.h"

class AptCharacterInst;
class AptScriptFunctionBase;
struct AptConstFile;

// Saved-input record types: the low two bits of the input word; INPUT_OTHER kinds use the rest of
// the byte (Apt 3.02.02 _AptActions.h).
#define INPUT_MOUSE         0x00
#define INPUT_KEYBOARD      0x01
#define INPUT_CHECKPOINT    0x02
#define INPUT_OTHER         0x03

#define INPUT_SCREENGRAB    ((0x00<<2)|INPUT_OTHER)
#define INPUT_CUSTOM        ((0x01<<2)|INPUT_OTHER)
#define INPUT_TRIGGER       ((0x02<<2)|INPUT_OTHER)

#define SET_SCREENGRAB_INPUT() (INPUT_SCREENGRAB)

/// The header of one saved-input record (the debug input recorder: records go to the game's
/// pfnDebugAddSavedInput and are played back from gSIPlayback): the tick it happened on.
/// Layout as the Skate 2 PDB and Apt 3.02.02 _AptActions.h.
struct AptSavedInputRecord
{
    unsigned int nTick;
};

/// A saved input event (8 bytes): the tick and the input word (the input type in the top byte;
/// e.g. 3 << 24 marks a screen grab, _addScreenGrabToSavedInputs).
struct AptSavedInputRecordInput : public AptSavedInputRecord
{
    unsigned int nInput;
};

/// The header of a saved custom event (8 bytes): INPUT_CUSTOM and the size of the game's buffer
/// recorded after it (AptAddCustomSavedInput; Apt 3.02.02 _AptActions.h).
struct AptSavedInputRecordCustom : public AptSavedInputRecord
{
    unsigned short nInputType;
    unsigned short nInputBufferSize;
};

/// A saved checkpoint: the type byte (SET_CHECKPOINT_INPUT) then the name of the file linked
/// (AptLinker::Update; Apt 3.02.02 _AptActions.h).
struct AptSavedInputRecordCheckpoint : public AptSavedInputRecord
{
    char szBuf[256];
};

#define SET_CHECKPOINT_INPUT(_type_) (INPUT_CHECKPOINT | ((_type_ & 0x1) << 2))

/// A saved trigger event (24 bytes): the input word and the analog trigger state (Skate 2 PDB,
/// Apt 3.02.02 _AptActions.h; _playbackSavedInputs reads it).
struct AptSavedInputRecordTriggers : public AptSavedInputRecordInput
{
    AptAnalogStickInfo mAnalogTriggerInfo;
};

// The record type is the first byte of a record's input word in the saved-input stream. On a
// big-endian system the writers move it there (a type-only word is shifted into the top byte, a
// key input word is written byte-reversed and reversed back on playback); on a little-endian
// system the low byte of the word is already first, so the words are written as they are.
#if defined(EA_SYSTEM_BIG_ENDIAN)
    #define APT_SAVEDINPUT_TYPE_WORD(_input_) (((_input_) << 24) & 0xff000000)
    #define APT_SAVEDINPUT_REVERSE_WORDS 1
#else
    #define APT_SAVEDINPUT_TYPE_WORD(_input_) (_input_)
    #define APT_SAVEDINPUT_REVERSE_WORDS 0
#endif

// Reading the saved-input stream (Apt 3.02.02 _AptActions.h; big endian: the words are aligned
// and read directly, the record type is in the first byte).
#define GET_UNALIGNED_U32(_ptr_) (*(unsigned int *)_ptr_)
#define GET_UNALIGNED_U16(_ptr_) (*(unsigned short *)_ptr_)
#define GET_TYPE_INPUT(_stream_) (*_stream_ & 0x03)
#define GET_OTHER_INPUT_TYPE(_stream_) (*_stream_ & 0x0f)
#define GET_ACTION_TYPE(_input_,_type_) \
    _type_ = (AptInputType)(((_input_ & (0x7fff << 17)) >> 17))

#define GET_ACTION_CONTROLLER(_input_,_controller_) \
    _controller_ = (AptInputController)(((_input_ & (0x00ff <<  2)) >> 2))

// The type and controller of an analog stick input (asserting that it is one).
#define GET_ANALOG_INPUT(_input_,_type_,_controller_) \
    { \
        APT_ASSERT(INPUT_IS_ANALOG(&_input_)); \
        GET_ACTION_TYPE(_input_,_type_); \
        GET_ACTION_CONTROLLER(_input_,_controller_); \
    }

// The input word of a queued key or analog input (Apt 3.02.02 _AptActions.h): the input type in
// bits 17..31, the state (or analog index) in bits 10..16, the controller in bits 2..9.
#define SET_KEYBOARD_INPUT(_type_,_state_,_controller_) (INPUT_KEYBOARD | ((_type_ & 0x7fff) << 17) | ((_state_ & 0x7f) << 10) | ((_controller_ & 0xff) << 2))
#define SET_ANALOG_INPUT(_type_,_index_,_controller_)   (INPUT_KEYBOARD | ((_type_ & 0x7fff) << 17) | ((_index_ & 0x7f) << 10) | ((_controller_ & 0xff) << 2))
#define SET_TRIGGER_INPUT() (INPUT_TRIGGER)

#define INPUT_IS_KEY(_stream_) (GET_TYPE_INPUT(_stream_) == INPUT_KEYBOARD)
// An analog stick input is a key input of type Left/RightAnalogStick (no gestures in 2.03).
#define INPUT_IS_ANALOG(_stream_) ( \
    (INPUT_IS_KEY(_stream_)) && \
        ( \
            ((AptInputType)((((*_stream_) & (0x7fff << 17)) >> 17)) == AptInputType_RightAnalogStick) || \
            ((AptInputType)((((*_stream_) & (0x7fff << 17)) >> 17)) == AptInputType_LeftAnalogStick) \
        ) \
    )

#define GET_INPUT(_input_,_type_,_state_,_controller_) \
    { \
        _type_ = (AptInputType)(((_input_ & (0x7fff << 17)) >> 17)); \
        _state_ = (AptInputState)(((_input_ & (0x7f << 10)) >> 10)); \
        _controller_ = (AptInputController)(((_input_ & (0xff << 2)) >> 2)); \
    }

/// The constant pool of the action stream being run (DefineDictionary): nItems string values.
struct AptConstantPool
{
    int nItems;
    AptValue **apItems;
};

/// The kinds of action script, as flags: the clip events (OnLoad ... KeyPress, the bits of a
/// clip's event mask) and the internal kinds the interpreter runs (frame and button actions,
/// function calls, constructors). Values from the Skate 2 PDB; the clip event flags match the
/// binary's _aClipEvents table.
enum AptActionType
{
    AptActionType_OnLoad = 1,
    AptActionType_EnterFrame = 2,
    AptActionType_Unload = 4,
    AptActionType_MouseMove = 8,
    AptActionType_MouseDown = 16,
    AptActionType_MouseUp = 32,
    AptActionType_KeyDown = 64,
    AptActionType_KeyUp = 128,
    AptActionType_Data = 256,
    AptActionType_Initialize = 512,
    AptActionType_Press = 1024,
    AptActionType_Release = 2048,
    AptActionType_ReleaseOutside = 4096,
    AptActionType_RollOver = 8192,
    AptActionType_RollOut = 16384,
    AptActionType_DragOver = 32768,
    AptActionType_DragOut = 65536,
    AptActionType_KeyPress = 131072,
    AptActionType_Wheel = 262144,
    AptActionType_Timer = 524288,
    AptActionType_Initclip = 1048576,
    AptActionType_FrameActions = 2097152,
    AptActionType_ButtonActions = 4194304,
    AptActionType_InternalFunctions = 8388608,
    AptActionType_ArraySortFunction = 16777216,
    AptActionType_AssoInstToClass = 33554432,
    AptActionType_CallFunction = 67108864,
    AptActionType_CallMethod = 134217728,
    AptActionType_ConstructorFunc = 268435456,
};

/// The clip event flags of a movie clip's event mask (onKeyDown, onMouseMove ...). Values from
/// the Skate 2 PDB; the binary's listener event table (AptAnimationTarget.cpp) uses them.
enum AptEventActionFlag
{
    AptEventActionFlag_OnLoad = 1,
    AptEventActionFlag_EnterFrame = 2,
    AptEventActionFlag_Unload = 4,
    AptEventActionFlag_MouseMove = 8,
    AptEventActionFlag_MouseDown = 16,
    AptEventActionFlag_MouseUp = 32,
    AptEventActionFlag_KeyDown = 64,
    AptEventActionFlag_KeyUp = 128,
    AptEventActionFlag_Data = 256,
    AptEventActionFlag_Initialize = 512,
    AptEventActionFlag_Press = 1024,
    AptEventActionFlag_Release = 2048,
    AptEventActionFlag_ReleaseOutside = 4096,
    AptEventActionFlag_RollOver = 8192,
    AptEventActionFlag_RollOut = 16384,
    AptEventActionFlag_DragOver = 32768,
    AptEventActionFlag_DragOut = 65536,
    AptEventActionFlag_KeyPress = 131072,
    AptEventActionFlag_Construct = 262144,
    AptEventActionFlag_Wheel = 524288,
    AptEventActionFlag_KeyEvents = 131264,
    AptEventActionFlag_MouseEvents = 654392,
    AptEventActionFlag_InputEvents = 131264,
    AptEventActionFlag_AllEvents = 131527,
};

/// The byte code opcodes (Flash's action codes plus Apt's own combined ones from 112 on); each
/// indexes AptActionInterpreter::sGlobalTable. Values as the Skate 2 PDB, checked against the
/// binary's table (entry n names AptActionn's handler; Apt 2.03 ends at BranchIfFalse, it has no
/// PushRegister).
enum Actions
{
AptActionInvalid = -1,
    AptActionEnd = 0,
    AptActionNextFrame = 4,
    AptActionPrevFrame = 5,
    AptActionPlay = 6,
    AptActionStop = 7,
    AptActionToggleQuality = 8,
    AptActionStopSounds = 9,
    AptActionAdd = 10,
    AptActionSubtract = 11,
    AptActionMultiply = 12,
    AptActionDivide = 13,
    AptActionEquals = 14,
    AptActionLessThan = 15,
    AptActionAnd = 16,
    AptActionOr = 17,
    AptActionNot = 18,
    AptActionStringEquals = 19,
    AptActionStringLength = 20,
    AptActionSubString = 21,
    AptActionPop = 23,
    AptActionToInteger = 24,
    AptActionGetVariable = 28,
    AptActionSetVariable = 29,
    AptActionSetTarget2 = 32,
    AptActionStringAdd = 33,
    AptActionGetProperty = 34,
    AptActionSetProperty = 35,
    AptActionCloneSprite = 36,
    AptActionRemoveSprite = 37,
    AptActionTrace = 38,
    AptActionStartDragMovie = 39,
    AptActionStopDragMovie = 40,
    AptActionStringLessThan = 41,
    AptActionCastOp = 43,
    AptActionImplementsOp = 44,
    AptActionThrow = 42,
    AptActionRandom = 48,
    AptActionMBLength = 49,
    AptActionCharToAscii = 50,
    AptActionAsciiToChar = 51,
    AptActionGetTimer = 52,
    AptActionMBSubString = 53,
    AptActionMBCharToAscii = 54,
    AptActionMBAsciiToChar = 55,
    AptActionDelete = 58,
    AptActionDelete2 = 59,
    AptActionDefineLocal = 60,
    AptActionCallFunction = 61,
    AptActionReturn = 62,
    AptActionModulo = 63,
    AptActionNewObject = 64,
    AptActionDefineLocal2 = 65,
    AptActionInitArray = 66,
    AptActionInitObject = 67,
    AptActionTypeOf = 68,
    AptActionTargetPath = 69,
    AptActionEnumerate = 70,
    AptActionAdd2 = 71,
    AptActionLessThan2 = 72,
    AptActionEquals2 = 73,
    AptActionToNumber = 74,
    AptActionToString = 75,
    AptActionPushDuplicate = 76,
    AptActionStackSwap = 77,
    AptActionGetMember = 78,
    AptActionSetMember = 79,
    AptActionIncrement = 80,
    AptActionDecrement = 81,
    AptActionCallMethod = 82,
    AptActionNewMethod = 83,
    AptActionInstanceOf = 84,
    AptActionEnumerate2 = 85,
    AptActionPushThis = 86,
    AptActionPushGlobal = 88,
    AptActionPush0 = 89,
    AptActionPush1 = 90,
    AptActionCallFuncAndPop = 91,
    AptActionCallFuncSetVar = 92,
    AptActionCallMethodPop = 93,
    AptActionCallMethodSetVar = 94,
    AptActionBitAnd = 96,
    AptActionBitOr = 97,
    AptActionBitXor = 98,
    AptActionBitLShift = 99,
    AptActionBitRShift = 100,
    AptActionBitURShift = 101,
    AptActionStrictEquals = 102,
    AptActionGreater = 103,
    AptActionExtends = 105,
    AptActionPushThisVariable = 112,
    AptActionPushGlobalVariable = 113,
    AptActionPushZeroSetVar = 114,
    AptActionPushTrue = 115,
    AptActionPushFalse = 116,
    AptActionPushNULL = 117,
    AptActionPushUndefined = 118,
    AptActionTraceStart = 119,
    AptActionGotoFrame = 129,
    AptActionGetUrl = 131,
    AptActionStoreRegister = 135,
    AptActionDefineDictionary = 136,
    AptActionWaitForFrame = 138,
    AptActionSetTarget = 139,
    AptActionGotoLabel = 140,
    AptActionDefineFunction2 = 142,
    AptActionTry = 143,
    AptActionWith = 148,
    AptActionPush = 150,
    AptActionBranchAlways = 153,
    AptActionGetUrl2 = 154,
    AptActionDefineFunction = 155,
    AptActionBranchIfTrue = 157,
    AptActionCallFrame = 158,
    AptActionGotoFrame2 = 159,
    AptActionPushString = 161,
    AptActionPushStringDictByte = 162,
    AptActionPushStringDictWord = 163,
    AptActionPushStringGetVar = 164,
    AptActionPushStringGetMember = 165,
    AptActionPushStringSetVar = 166,
    AptActionPushStringSetMember = 167,
    AptActionStringDictByteGetVar = 174,
    AptActionStringDictByteGetMember = 175,
    AptActionDictCallFuncPop = 176,
    AptActionDictCallFuncSetVar = 177,
    AptActionDictCallMethodPop = 178,
    AptActionDictCallMethodSetVar = 179,
    AptActionPushFloat = 180,
    AptActionPushByte = 181,
    AptActionPushWord = 182,
    AptActionPushDWord = 183,
    AptActionBranchIfFalse = 184,
    LastAptAction = 185,
};

// The operands that follow an opcode in a resolved action stream (aligned to 4 bytes; Apt 3.02.02
// _AptActions.h; the handlers step pInstruction over them).

/// Operand of GotoFrame: the frame number.
struct AptAction_GotoFrame
{
    int nFrame;
};

/// Operand of GotoFrame2: whether to play after the jump.
struct AptAction_GotoFrame2
{
    int bPlay;
};

/// Operand of GetUrl: the URL and the target window.
struct AptAction_GetUrl
{
    char *szUrl;
    char *szWin;
};

/// Operand of SetTarget: the target path.
struct AptAction_SetTarget
{
    char *szTarget;
};

/// Operand of GotoLabel: the frame label.
struct AptAction_GotoLabel
{
    char *szLabel;
};

/// Operand of PushString: the string.
struct AptAction_PushString
{
    char *szStringToBePushed;
};

/// Operand of Push (and DefineDictionary, same layout): the values to push.
struct AptAction_Push
{
    mutable AptConstantPool items;
};

/// Operand of the branches: the jump distance from the end of the operand.
struct AptAction_BranchAddress
{
    int nTargetDelta;
};

/// Operand of StoreRegister: the register number.
struct AptAction_StoreRegister
{
    int nRegister;
};

/// Operand of With: where the with block ends.
struct AptAction_With
{
    unsigned char *pEnd;
};

/// Operand of DefineFunction (24 bytes, the function's byte code follows it): name, parameter
/// names and the function's own constant pool (offsets read in AptScriptFunction1's accessors).
struct AptAction_DefineFunction
{
    const char *szName;
    int nParams;
    char **aszParams;
    int nCodeSize;
    mutable AptConstantPool constantPool;
};

/// One DefineFunction2 parameter: the register it is preloaded into, or 0 to make it a local
/// variable named szParamName.
struct AptRegisterParam
{
    unsigned int nRegister;
    char *szParamName;
};

/// The bits of AptAction_DefineFunction2::nFlags (bit numbers): which values a DefineFunction2
/// call preloads into registers or suppresses (Apt 3.02.02 values; AptScriptFunction2 tests them).
enum AptDefinefunction2FlagsType
{
    DF2_PreloadThisFlag = 0,
    DF2_suppressThisFlag,
    DF2_PreloadArgumentsFlag,
    DF2_SuppressArgumentsFlag,
    DF2_PreloadSuperFlag,
    DF2_SuppressSuperFlag,
    DF2_PreloadRootFlag,
    DF2_PreloadParentFlag,
    DF2_PreloadGlobalFlag
};

/// Operand of DefineFunction2 (28 bytes, the function's byte code follows it): as DefineFunction
/// plus the register count and the preload/suppress flags (offsets read in AptScriptFunction2's
/// accessors).
struct AptAction_DefineFunction2
{
    const char *szName;
    int nParams;
    short nRegisterCount;
    short nFlags;

    AptRegisterParam *aszParams;
    int nCodeSize;
    mutable AptConstantPool constantPool;

    /// \return  Nonzero if the flag \a eType is set (always inlined: not in the binary).
    int getDF2Flag(AptDefinefunction2FlagsType eType) const
    {
        return (nFlags & (1 << eType));
    }
};

/// The flags of a try block (AptAction_TryCatchFinallyBlock::uFlags; Apt 3.02.02 values).
enum AptTryCatchBlockFlagsType
{
    TCFB_HasCatchBlock             = 1,
    TCFB_HasFinallyBlock           = 2,
    TCFB_PutCaughtObjectInRegister = 4
};

/// Operand of Try (20 bytes, the try, catch and finally code follow it in that order): the size
/// of each block, the flags and where the caught object goes (a register or a variable).
struct AptAction_TryCatchFinallyBlock
{
    unsigned int uTryCodeSize;
    unsigned int uCatchCodeSize;
    unsigned int uFinallyCodeSize;
private:
    unsigned char uFlags;
    unsigned char uAlignment1;
    unsigned char uAlignment2;
public:
    unsigned char uCaughtRegister;
    char *szCaughtVarName;

    bool hasCatchBlock() const
    {
        return (uFlags & TCFB_HasCatchBlock) != 0;
    }

    bool hasFinallyBlock() const
    {
        return (uFlags & TCFB_HasFinallyBlock) != 0;
    }

    bool putCaughtObjectInRegister() const
    {
        return (uFlags & TCFB_PutCaughtObjectInRegister) != 0;
    }

    /// \return  The try block's code (right after this operand).
    unsigned char *getTryBlockBase() const
    {
        return (unsigned char *)(this + 1);
    }

    /// \return  The catch block's code.
    unsigned char *getCatchBlockBase() const
    {
        return (unsigned char *)(this + 1) + uTryCodeSize;
    }

    /// \return  The finally block's code.
    unsigned char *getFinallyBlockBase() const
    {
        return (unsigned char *)(this + 1) + uTryCodeSize + uCatchCodeSize;
    }
};

/// An action stream in the movie data (an offset until resolved).
struct AptActionBlock
{
    unsigned char *aActionStream;
};

/// The handler of one clip event (12 bytes): the events (AptActionType clip event flags) and the
/// key code that trigger it, and its actions.
struct AptEventActionBlock
{
    int nTriggers;
    int nKeyCode;
    AptActionBlock actions;
};

/// The clip event handlers of a placed object (8 bytes, AptControlPlaceObject2::pActions; AptMovie::resolve).
struct AptEventActionSet
{
    int nEventActions;
    AptEventActionBlock *aEventActions;
};

/// The button state transitions that run a button's condition actions (Apt 3.02.02 values).
enum AptActionConditionFlag
{
    AptActionConditionFlag_IdleToOverUp         = 0x01,
    AptActionConditionFlag_OverUpToIdle         = 0x02,
    AptActionConditionFlag_OverUpToOverDown     = 0x04,
    AptActionConditionFlag_OverDownToOverUp     = 0x08,
    AptActionConditionFlag_OverDownToOutDown    = 0x10,
    AptActionConditionFlag_OutDownToOverDown    = 0x20,
    AptActionConditionFlag_OutDownToIdle        = 0x40,
    AptActionConditionFlag_IdleToOverDown       = 0x80,
    AptActionConditionFlag_OverDownToIdle       = 0x100,
    AptActionConditionFlag_KeyPress             = 0xFE00,
};

/// The actions of a button for a set of AptActionConditionFlag transitions (8 bytes; buttons are
/// compiled out of this build, so nothing uses it).
struct AptActionConditionBlock
{
    int nConditions;
    AptActionBlock actions;
};

/// What PrepareForExecution needs to run a function or event: the context ("this"), the function
/// value, the name for the debug call stack and the kind of action. Member order of this version
/// from the binary (the inline constructor 0x839E4870 stores its arguments at +0, +4, +8, +12;
/// PrepareForExecution reads the name at +8 and the function value at +4); Skate 2 and Apt
/// 3.02.02 put m_strFunction first.
struct AptActionSetup
{
    AptValue *m_pContext;
    AptValue *m_pFuncValue;
    const char *m_strFunction;
    AptActionType m_eType;

    // 0x839E4870
    AptActionSetup(AptValue *pContext, AptValue *pFuncValue, const char *strFunction, AptActionType eType)
        : m_pContext(pContext), m_pFuncValue(pFuncValue), m_strFunction(strFunction), m_eType(eType)
    {
    }
};

// Declares the setup oActionSetup for PrepareForExecution / CleanupAfterExecution (Apt 3.02.02).
#define APT_DEFINE_ACTION_SETUP(_pContext, _pFuncValue, _strFunction, _eType) \
    AptActionSetup oActionSetup(_pContext, _pFuncValue, _strFunction, _eType)

/**
  \brief Apt's ActionScript interpreter (120 bytes; one instance, gAptActionInterpreter).

  runStream executes an action stream: each opcode's handler (sGlobalTable) works on the value
  stack and on the stream's LocalContextT. The other stacks keep the with scopes, the setTarget
  targets, the "this" values and the objects created during the call; debugCallStack names the
  functions being run for the debugger.
*/
struct AptActionInterpreter
{
    /// One entry of the debug call stack (12 bytes): the function, its context and the kind of action.
    struct DebugCallStackInfo_t
    {
        EAStringC sFunctionName;
        AptValue *pFunctionContext;
        AptActionType eActionType;

        /**
          \brief Makes an entry.
          \param sFuncName  The function's name.
          \param pContext   The context ("this") it runs in.
          \param eType      The kind of action.
        */
        // 0x83A087E0
        DebugCallStackInfo_t(EAStringC sFuncName, AptValue *pContext, AptActionType eType)
        {
            sFunctionName = sFuncName;
            pFunctionContext = pContext;
            eActionType = eType;
        }

        DebugCallStackInfo_t(EAStringC, AptValue *);

        // 0x83A08840
        ~DebugCallStackInfo_t()
        {
            pFunctionContext = NULL;
        }

        /**
          \brief Allocates an entry from the non-GC pool (the pool stores the size in front of it).
          \param size  Size of the object in bytes.
          \return      The memory for the new object.
        */
        // 0x83A02228
        static void *operator new(unsigned int size)
        {
            return gpNonGCPoolManager->SizeVerifyAllocate(size);
        }

        /**
          \brief Returns an entry to the non-GC pool, asserting it was allocated with \a size bytes.
          \param p     The object's memory.
          \param size  Size of the object in bytes.
        */
        // 0x83A02238
        static void operator delete(void *p, unsigned int size)
        {
            gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
        }

        static void *operator new[](unsigned int);

        static void operator delete[](void *);
    };

    typedef AptActionInterpreter::DebugCallStackInfo_t DebugCallStackInfoT;

    /// The state of one running action stream: the next instruction, the scope (current
    /// character, with object and where its scope ends, super), whether a return was reached
    /// and the character the stream belongs to.
    struct LocalContextT
    {
        const unsigned char *pInstruction;
        AptCIH *pCurrentContext;
        AptValue *pCurWith;
        unsigned char *pRemoveWithAt;
        AptValue *pSuper;
        bool bEncounteredReturn;
        AptCharacterInst *pParentCharacter;
    };

    typedef void (*_FunctionAptAction)(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    /// An opcode's handler; mCheckAlignment is the opcode itself (AptActionInvalid for unused codes).
    struct FunctionTable
    {
        Actions mCheckAlignment;
        void (*mFunctionPointer)(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);
    };

    AptBasePtrStack<AptValue> stack;
    AptValuePtrStack<AptValue> withStack;
    AptValuePtrStack<AptValue> setTargetStack;
    AptValuePtrStack<AptValue> thisStack;
    AptValuePtrStack<AptValue> createdObjectsStack;
    AptScriptFunctionBase *mpCurrentFunction;
    AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t> debugCallStack;
    AptConstantPool constantPool;
    unsigned int input;
    AptValue *apRegisters[4];
    int nThisCount;

private:
    AptValue *mpThrownValue;
    int mnStackFrameBase;

public:
    bool mbSkipTraceBytecodes;
    bool bShutDown;
    bool bRunningInitActions;

private:
    static AptActionInterpreter::FunctionTable sGlobalTable[LastAptAction];

public:
    /// \return  Whether an ActionScript exception is being thrown.
    // 0x839E4888
    bool hasThrownValue() const
    {
        return (mpThrownValue != NULL);
    }

    void *PrepareForExecution(AptActionSetup *);

    void *PrepareForExecution(const char *);

    void CleanupAfterExecution(void *, AptActionSetup *);

    void CleanupAfterExecution(const char *, void *);

    /// \return  Whether the stack is being unwound (an exception is being thrown).
    // 0x839E48A0
    bool doUnwindStack() const
    {
        return hasThrownValue();
    }

    /// \return  The value being thrown, or NULL.
    // 0x839E48B8
    AptValue *getThrownValue() const
    {
        return mpThrownValue;
    }

    /// Throws \a pThrown (ActionScript throw): keeps a reference to it until it is caught.
    // 0x839E48C0
    void throwValue(AptValue *pThrown)
    {
        pThrown->AddRef();
        mpThrownValue = pThrown;
    }

    /// The exception was caught: drops the reference to the thrown value.
    // 0x839E4910
    void clearThrownValue()
    {
        mpThrownValue->Release();
        mpThrownValue = NULL;
    }

    void initialize(const AptInitParmsT &);

    void shutdown();

    const unsigned char *runStream(const unsigned char *, AptCIH *, int, AptCharacterInst *);

    static void resolveStream(unsigned char *, unsigned char *, AptConstFile *, int *);

    static void unresolveStream(unsigned char *, unsigned char *, int *);

    static void valueToObject(AptValue *, AptValue *, AptValue *, AptValue **);

    bool setVariable(AptValue *, AptValue *, const EAStringC *, AptValue *, int bGlobal = 1,
                     int bLookInFunctionScope = 1, int bIsMember = 0);

    AptValue *getVariable(AptValue *, AptValue *, const EAStringC *, int bGlobal = 1,
                          int bLookInFunctionScope = 1, int bIsMember = 0);

    static AptValue *getObject(AptValue *, AptValue *, const EAStringC *);

    static bool getContext(AptValue *, AptValue *, const EAStringC *, AptValue **, char *);

    static bool getContext(AptValue *, AptValue *, const EAStringC *, AptValue **, EAStringC &);

    static void getName(AptCIH *, EAStringC &);

    static void getName2(AptCIH *, EAStringC &);

    static bool isObjectOfType(AptValue *, AptValue *);

    void callFunction(AptValue *, AptValue *, int, AptValue *, AptValue *);

    AptValue *stackAt(const int) const;

    AptValue *stackGetPop();

    void stackPushIndirect(AptValue *const);

    void stackPush(AptValue *const);

    void stackPop(const int);

    void stackPop();

    void stackPushNoInc(AptValue *const);

    void stackPopNoDec();

    void stackPopAndPush(const int, AptValue *const);

    void stackSafePop(const int);

    void loadVariables(AptValue *, AptValue *, const EAStringC *);

    static AptValue *cbCallMethod_hitTest(AptCIH *, int);

    static AptValue *cbCallMethod_setInterval(AptValue *, int);

    static AptValue *cbCallMethod_clearInterval(AptValue *, int);

    static AptValue *cbCallMethod_isNaN(AptValue *, int);

    static AptValue *cbCallMethod_unescape(AptValue *, int);

    static AptValue *cbCallMethod_escape(AptValue *, int);

    static AptValue *cbCallMethod_boolean(AptValue *, int);

    static AptValue *cbCallMethod_ASSetPropFlags(AptValue *, int);

    AptValue *_doCloneSprite(AptCIH *, AptValue *, AptValue *, AptValue *, int, AptValue *);

private:
    const char *urlDecode(const char *, EAStringC &, EAStringC &);

    bool isFSCommand(const char *);

    int doFSCommand(const char *, const char *);

    static void _parseStream(unsigned char *, unsigned char *, AptConstFile *, int *);

    AptObject *_createObject(AptValue *, AptValue *, const EAStringC *, int, bool);

    void _doEnumerate(AptValue *, AptValue *);

    static void _FunctionAptActionEnd(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionNextFrame(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPrevFrame(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPlay(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStop(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionToggleQuality(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStopSounds(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionAdd(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionSubtract(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionMultiply(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDivide(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionEquals(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionLessThan(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionAnd(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionOr(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionNot(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStringEquals(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStringLength(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionSubString(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPop(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionToInteger(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGetVariable(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionSetVariable(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionSetTarget2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStringAdd(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGetProperty(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionSetProperty(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCloneSprite(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionRemoveSprite(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionTrace(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStartDragMovie(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStopDragMovie(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStringLessThan(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionRandom(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionMBLength(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCharToAscii(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionAsciiToChar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGetTimer(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionMBSubString(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionMBCharToAscii(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionMBAsciiToChar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDelete(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDelete2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDefineLocal(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCallFunction(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionReturn(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionModulo(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionNewObject(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDefineLocal2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionInitArray(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionInitObject(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionTypeOf(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionTargetPath(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionEnumerate(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionAdd2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionLessThan2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionEquals2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionToNumber(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionToString(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushDuplicate(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStackSwap(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGetMember(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionSetMember(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionIncrement(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDecrement(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCallMethod(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionNewMethod(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionEnumerate2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBitAnd(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBitOr(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBitXor(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBitLShift(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBitRShift(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBitURShift(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStrictEquals(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGreater(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGotoFrame(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGetUrl(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStoreRegister(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDefineDictionary(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionWaitForFrame(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionSetTarget(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGotoLabel(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDefineFunction2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionWith(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPush(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGetUrl2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDefineFunction(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBranchIfTrue(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCallFrame(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionGotoFrame2(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBranchAlways(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushThis(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushGlobal(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPush0(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPush1(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCallFuncAndPop(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCallFuncSetVar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCallMethodPop(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCallMethodSetVar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushThisVariable(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushGlobalVariable(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushZeroSetVar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushTrue(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushFalse(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushNULL(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushUndefined(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionTraceStart(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushString(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushStringDictByte(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushStringDictWord(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushStringGetVar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushStringGetMember(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushStringSetVar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushStringSetMember(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStringDictByteGetVar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionStringDictByteGetMember(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDictCallFuncPop(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDictCallFuncSetVar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDictCallMethodPop(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionDictCallMethodSetVar(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushFloat(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushByte(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushWord(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionPushDWord(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionBranchIfFalse(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionExtends(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionCastOp(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionImplementsOp(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionTry(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionThrow(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);

    static void _FunctionAptActionInstanceOf(AptActionInterpreter *const, AptActionInterpreter::LocalContextT *const);
};

/// The action interpreter (defined in AptActionInterpreter.cpp).
extern AptActionInterpreter gAptActionInterpreter;

#endif // APT__APTACTIONS_H
