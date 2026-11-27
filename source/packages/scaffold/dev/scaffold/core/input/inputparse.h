// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Input map scripts: the preprocessor, the parser that compiles their expressions into input
/// opcode programs, and the interpreter that runs those programs over a pad.

#ifndef SCAFFOLD_CORE_INPUT_INPUTPARSE_H
#define SCAFFOLD_CORE_INPUT_INPUTPARSE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inputmap.h"  // eButtonModifiers
#include "xcore/impl/assert.h"     // XCORE_ASSERT, arraysize

/// Registers of the input opcode programs: temporaries (also the output registers of compiled
/// expressions), then the configuration values, then one register per button and modifier
/// (ButtonToRegister: 96 + button * kButtonModifierNum + modifier).
enum
{
    kFirstTempRegister = 0,
    kNumTempRegisters = 64,
    kNumConfigRegisters = 32,
    kNumInputButtons = 154,
};

class cInputPad;

/// scaffold types (scaffold.lib).
enum eInputOpCodes
{
    kInputOpCodeLoad = 0,
    kInputOpCodeMove = 1,
    kInputOpCodeBranchFalse = 2,
    kInputOpCodeBranch = 3,
    kInputOpCodeOr = 4,
    kInputOpCodeAnd = 5,
    kInputOpCodeGR = 6,
    kInputOpCodeGE = 7,
    kInputOpCodeLS = 8,
    kInputOpCodeLE = 9,
    kInputOpCodeEQ = 10,
    kInputOpCodeNE = 11,
    kInputOpCodeAdd = 12,
    kInputOpCodeSub = 13,
    kInputOpCodeMul = 14,
    kInputOpCodeDiv = 15,
    kInputOpCodeMax = 16,
    kInputOpCodeMin = 17,
    kInputOpCodePow = 18,
    kInputOpCodeAtan2 = 19,
    kInputOpCodeAtan = 20,
    kInputOpCodeSin = 21,
    kInputOpCodeCos = 22,
    kInputOpCodeExp = 23,
    kInputOpCodeLog = 24,
    kInputOpCodeFloor = 25,
    kInputOpCodeCeil = 26,
    kInputOpCodeAbs = 27,
    kInputOpCodeSqrt = 28,
    kInputOpCodeMinRadian = 29,
    kInputOpCodeNeg = 30,
    kInputOpCodeNot = 31,
    kInputOpCodeEnd = 32,
};

struct tInputOpCodeBase
{
    unsigned int opcode : 6;
    unsigned int pad : 26;
};

struct tInputOpCodeBinary
{
    unsigned int opcode : 6;
    unsigned int dest : 6;
    unsigned int operand1 : 10;
    unsigned int operand2 : 10;
};

struct tInputOpCodeBranch
{
    unsigned int opcode : 6;
    unsigned int operand : 10;
    unsigned int offset : 16;
};

struct tInputOpCodeFloat
{
    float value;
};

struct tInputOpCodeLoad
{
    unsigned int opcode : 6;
    unsigned int dest : 6;
    unsigned int pad : 20;
};

struct tInputOpCodeUnary
{
    unsigned int opcode : 6;
    unsigned int dest : 6;
    unsigned int operand : 10;
    unsigned int pad : 10;
};

union tInputOpCode
{
    tInputOpCodeBase Base;
    tInputOpCodeUnary Unary;
    tInputOpCodeBinary Binary;
    tInputOpCodeBranch Branch;
    tInputOpCodeLoad Load;
    tInputOpCodeFloat Float;
};

/// Interpreter of compiled input map programs (tInputOpCode): Execute runs a program over a pad's
/// buttons and returns the value it computes, using 64 temporary and 32 configuration registers.
class cInputExec
{
    eButtonModifiers mDefaultButtonModifier;
    cInputPad *mPad;
    float mTemp[64];
    float mConfig[32];

public:
    cInputExec();

    // The asserts pass the original header's line numbers.

    /// Sets the modifier GetButton applies to kButtonModifierDefault references (a real modifier).
    // 0x83736220
    void SetDefaultButtonModifer(eButtonModifiers modifier)
    {
#line 374
        XCORE_ASSERT(modifier != kButtonModifierDefault);
        mDefaultButtonModifier = modifier;
    }

    /// Sets configuration register idx (the assert, as in the original, accepts any idx).
    // 0x83736280
    void SetConfigValue(int idx, float value)
    {
#line 375
        XCORE_ASSERT(idx > 0 || idx < kNumConfigRegisters);
        mConfig[idx] = value;
    }

    float Execute(cInputPad *pad, tInputOpCode *program);

protected:
    float GetButton(int button, eButtonModifiers modifier);

    float GetConfig(int reg);

private:
    float GetRegister(int reg);

    float &GetTempReg(int reg);
};

/// Parser of input map scripts (after cInputPreProcessor): statements "name = expression;" are parsed
/// into trees of tParseNode, and CompileStatement compiles a named expression into an input opcode
/// program for cInputExec.
class cInputMapParser
{
public:
    /// Kind of a parse tree node: leaves (reference, button, config, constant), then the operators.
    enum eNodeType
    {
        kNodeNull = 0,
        kNodeReference = 1,
        kNodeButton = 2,
        kNodeConfig = 3,
        kNodeConstant = 4,
        kNodeSelection = 5,
        kNodeOr = 6,
        kNodeAnd = 7,
        kNodeGR = 8,
        kNodeGE = 9,
        kNodeLS = 10,
        kNodeLE = 11,
        kNodeEQ = 12,
        kNodeNE = 13,
        kNodeAdd = 14,
        kNodeSub = 15,
        kNodeMul = 16,
        kNodeDiv = 17,
        kNodeNeg = 18,
        kNodeNot = 19,
        kNodeMax = 20,
        kNodeMin = 21,
        kNodePow = 22,
        kNodeAtan2 = 23,
        kNodeAtan = 24,
        kNodeSin = 25,
        kNodeCos = 26,
        kNodeExp = 27,
        kNodeLog = 28,
        kNodeFloor = 29,
        kNodeCeil = 30,
        kNodeAbs = 31,
        kNodeSqrt = 32,
        kNodeMinRadian = 33,
    };

    struct tIdentifier;

    /// Node of an expression parse tree: Type selects the member of the union that is valid.
    struct tParseNode
    {
        cInputMapParser::eNodeType Type;
        union
        {
            struct
            {
                cInputMapParser::tParseNode *Operand;
            } Unary;
            struct
            {
                cInputMapParser::tParseNode *Operand[2];
            } Binary;
            struct
            {
                cInputMapParser::tParseNode *Operand[3];
            } Trinary;
            struct
            {
                float Value;
            } Constant;
            struct
            {
                cInputMapParser::tIdentifier *Ident;
                eButtonModifiers Modifier;
            } Reference;
            struct
            {
                int Number;
                eButtonModifiers Modifier;
            } Button;
            struct
            {
                int Number;
            } Config;
        };
    };

    /// A named expression ("name = expression;").
    struct tIdentifier
    {
        char Name[64];
        cInputMapParser::tParseNode *Expression;
    };

    /// Lexical token of the script reader.
    enum eToken
    {
        kTokenEOF = 0,
        kTokenError = 1,
        kTokenIdent = 2,
        kTokenAssign = 3,
        kTokenPeriod = 4,
        kTokenSemicolon = 5,
        kTokenQuestion = 6,
        kTokenColon = 7,
        kTokenComma = 8,
        kTokenOpenBracket = 9,
        kTokenCloseBracket = 10,
        kTokenConstant = 11,
        kTokenOr = 12,
        kTokenAnd = 13,
        kTokenGR = 14,
        kTokenGE = 15,
        kTokenLS = 16,
        kTokenLE = 17,
        kTokenEQ = 18,
        kTokenNE = 19,
        kTokenPlus = 20,
        kTokenMinus = 21,
        kTokenMul = 22,
        kTokenDiv = 23,
        kTokenNot = 24,
        kTokenMax = 25,
        kTokenMin = 26,
        kTokenPow = 27,
        kTokenAtan2 = 28,
        kTokenAtan = 29,
        kTokenSin = 30,
        kTokenCos = 31,
        kTokenExp = 32,
        kTokenLog = 33,
        kTokenFloor = 34,
        kTokenCeil = 35,
        kTokenAbs = 36,
        kTokenSqrt = 37,
        kTokenMinRadian = 38,
    };

private:
    const char *mFile;
    unsigned __int64 mFileLength;
    const char *mFilePointer;
    char mFileName[128];
    int mLineNumber;
    bool mIsLineStart;
    bool mErrorFlag;
    cInputMapParser::eToken mCurrentToken;
    char mTokenText[64];
    float mTokenValue;
    cInputMapParser::tParseNode *mFreeParseNodes;
    cInputMapParser::tParseNode mParseNodes[2048];
    int mNumIdentifiers;
    cInputMapParser::tIdentifier mIdentifiers[512];
    cInputMapParser::tIdentifier *mCurrentIdentifier;
    int mFreeRegisters[63];
    int mNumFreeRegisters;

public:
    cInputMapParser(const char *file, unsigned __int64 length);

    // 0x83748E08
    virtual ~cInputMapParser()
    {
    }

    int CompileStatement(const char *id, tInputOpCode *codes, int clen, eButtonModifiers defaultModifier);

private:
    void ReadToken();

    // The asserts pass the original header's line numbers.

    // 0x83735FA0
    cInputMapParser::eToken GetToken()
    {
        return mCurrentToken;
    }

    /// The text of the current token, which must be an identifier.
    // 0x83735FA8
    const char *GetTokenText()
    {
#line 287
        XCORE_ASSERT(mCurrentToken == kTokenIdent);
        return mTokenText;
    }

    /// The value of the current token, which must be a constant.
    // 0x83736000
    float GetTokenValue()
    {
#line 288
        XCORE_ASSERT(mCurrentToken == kTokenConstant);
        return mTokenValue;
    }

    /// The character off characters past the read position, or -1 past the end of the file.
    // 0x83736058
    int GetChar(int off)
    {
        const char *charPos = mFilePointer + off;
        if (charPos >= mFile + mFileLength)
            return -1;
        return (unsigned char)*charPos;
    }

    /// Moves the read position one character on (not past the end of the file).
    // 0x83736080
    void ReadChar()
    {
        if (mFilePointer < mFile + mFileLength)
            ++mFilePointer;
    }

    // 0x837360A8
    bool IsAlpha(char c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    // 0x837360E8
    bool IsDigit(char c)
    {
        return c >= '0' && c <= '9';
    }

    // 0x83736110
    bool IsSpace(char c)
    {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    }

    cInputMapParser::tParseNode *NewParseNode();

    void FreeParseNode(cInputMapParser::tParseNode *node);

    void Error(const char *err, ...);

    void SkipPastSemicolon();

    int LookupButtonName(const char *name);

    eButtonModifiers LookupModifierName(const char *name);

    int LookupConfigName(const char *name);

    cInputMapParser::tIdentifier *LookupIdentifierName(const char *name);

    int ButtonToRegister(int button, int modifier);

    int ConfigToRegister(int config);

    void ParseFile();

    void ParseStatement();

    cInputMapParser::tParseNode *ParseExpression();

    cInputMapParser::tParseNode *ParseOr();

    cInputMapParser::tParseNode *ParseAnd();

    cInputMapParser::tParseNode *ParseCompare();

    cInputMapParser::tParseNode *ParseSum();

    cInputMapParser::tParseNode *ParseProduct();

    cInputMapParser::tParseNode *ParseTerm();

    cInputMapParser::tParseNode *ParseBinaryFunc(cInputMapParser::eNodeType type);

    cInputMapParser::tParseNode *ParseUnaryFunc(cInputMapParser::eNodeType type);

    int CompileParseNode(cInputMapParser::tParseNode *node, int &reg, tInputOpCode *codes, int clen, eButtonModifiers defaultModifier);

    int CompileBinaryNode(cInputMapParser::tParseNode *node, int &reg, tInputOpCode *codes, int clen, eInputOpCodes opcode, eButtonModifiers defaultModifier);

    int CompileUnaryNode(cInputMapParser::tParseNode *node, int &reg, tInputOpCode *codes, int clen, eInputOpCodes opcode, eButtonModifiers defaultModifier);

    /// Gives reg a free output register unless it already holds one (reg < 0 asks for one); reg
    /// stays negative when none is free.
    // 0x83736148
    void GetOutputRegister(int &reg)
    {
        if (reg < 0 && mNumFreeRegisters > 0)
            reg = mFreeRegisters[--mNumFreeRegisters];
    }

    /// Whether reg is an output register (a temporary register).
    // 0x83736188
    bool IsOutputRegister(int reg)
    {
        return reg >= kFirstTempRegister && reg < kFirstTempRegister + kNumTempRegisters;
    }

    /// Returns reg to the free output registers if it is one (other registers are not allocated).
    // 0x837361A0
    void FreeOutputRegister(int reg)
    {
        if (IsOutputRegister(reg))
        {
#line 322
            XCORE_ASSERT(mNumFreeRegisters < arraysize(mFreeRegisters));
            mFreeRegisters[mNumFreeRegisters++] = reg;
        }
    }
};

/// Preprocessor of input map files: LoadFileSize reads a file with its included files into one buffer,
/// strips the comments and writes line tags so the parser can report the original file and line.
class cInputPreProcessor
{
public:
    /// A file being read: its data, length, read position and current line.
    struct tInputSource
    {
        const char *Data;
        unsigned __int64 DataLen;
        const char *ReadPtr;
        int LineNumber;
    };

private:
    int mOutputTop;
    int mOutputLen;
    char *mOutputBuf;
    int mCurrentChar;

public:
    char *LoadFileSize(const char *fn, int *size);

private:
    void ReadFile(const char *path, const char *fn);

    void ReadChar(cInputPreProcessor::tInputSource &isrc);

    bool CopyLine(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn);

    void ReadCmdLine(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn);

    void SkipCppComment(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn);

    void SkipCComment(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn);

    void SkipToEOL(cInputPreProcessor::tInputSource &isrc);

    void Error(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn, const char *err);

    void WriteString(const char *d);

    void WriteChar(char c);

    void WriteTagLine(int line, const char *name);
};

#endif // SCAFFOLD_CORE_INPUT_INPUTPARSE_H
