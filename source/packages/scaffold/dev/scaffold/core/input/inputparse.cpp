// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Input map scripts: cInputMapParser reads a map file ("name = expression;" statements over buttons,
/// configuration values and named expressions), folds constants and compiles named expressions into
/// input opcode programs; cInputPreProcessor loads a map file with its included files and strips
/// the comments; cInputExec runs a compiled program over a pad.
///
/// The asserts (and the print in cInputMapParser::Error) pass __LINE__ and the binary has those
/// numbers: the #line directives put them on their lines of the original file.

#include "inputparse.h"

#include "inputpad.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"
#include "xcore/impl/xallocator.h"

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <xboxmath.h>

namespace {

enum
{
    // Registers of the opcode programs: the temporaries (inputparse.h), then the configuration
    // registers, then kButtonModifierNum registers per button (one per modifier).
    kFirstConfigRegister = kFirstTempRegister + kNumTempRegisters,      // 64
    kFirstButtonRegister = kFirstConfigRegister + kNumConfigRegisters,  // 96

    // The configuration registers by name (LookupConfigName): "padtype", "arg0".."arg3",
    // "garg0".."garg3", "config0".."config22".
    kConfigPadType = 0,
    kConfigArg = 1,
    kNumConfigArgs = 4,
    kConfigGlobalArg = kConfigArg + kNumConfigArgs,             // 5
    kNumConfigGlobalArgs = 4,
    kConfigValue = kConfigGlobalArg + kNumConfigGlobalArgs,     // 9
    kNumConfigValues = kNumConfigRegisters - kConfigValue,      // 23

    // Characters kept of a token (mTokenText, 64 with the terminator) and of the file name of a
    // line directive (mFileName, 128).
    kMaxTokenLength = 63,
    kMaxFileNameLength = 127,

    // Size of the preprocessor's file name buffers.
    kPreProcessPathSize = 160,

    // The preprocessor's output buffer: its first size, and the least it grows by.
    kOutputStartSize = 2048,
    kOutputGrowth = 1024,

    // Branch offsets are 16 bits: they must be below kBranchOffsetRange.
    kBranchOffsetRange = 1 << 16
};

} // namespace

/**
  \brief Parses the map file text: every statement is parsed (and its expression folded) now, and
         CompileStatement compiles the named expressions later.
  \param file    The map file text, after cInputPreProcessor (it must stay valid while parsing).
  \param length  Its length.
*/
// 0x83748CD0
cInputMapParser::cInputMapParser(const char *file, unsigned __int64 length)
    : mFile(file),
      mFileLength(length),
      mFilePointer(file)
{
    mNumIdentifiers = 0;
    mFileName[0] = 0;
    mLineNumber = 1;
    mIsLineStart = true;
    mErrorFlag = false;

    // Output registers 63..1 are free (1 is taken first); register 0 is the result register of
    // every statement (CompileStatement).
    mNumFreeRegisters = 0;
    for (int reg = kNumTempRegisters - 1; reg > 0; reg--)
        mFreeRegisters[mNumFreeRegisters++] = reg;
#line 28
    XCORE_ASSERT(mNumFreeRegisters == arraysize(mFreeRegisters));

    // All parse nodes are free, linked through Unary.Operand.
    mFreeParseNodes = mParseNodes;
    for (int i = 0; i < arraysize(mParseNodes) - 1; i++)
        mParseNodes[i].Unary.Operand = &mParseNodes[i + 1];
    mParseNodes[arraysize(mParseNodes) - 1].Unary.Operand = NULL;

    ParseFile();
}

/**
  \brief Reports an error at the current file and line ("file(line): message") and marks the parse
         as failed.
  \param err  printf-style message format, followed by its arguments.
*/
// 0x837364F0
void cInputMapParser::Error(const char *err, ...)
{
    char buf[1024];
    va_list va;

    va_start(va, err);
    int len = sprintf(buf, "%s(%d): ", mFileName, mLineNumber);
    vsprintf(buf + len, err, va);
    va_end(va);
#line 46
    XCORE_SPAM("%s\n", buf);
    mErrorFlag = true;
}

/**
  \brief Skips the tokens up to and including the next ';' (error recovery).
*/
// 0x8373BBA8
void cInputMapParser::SkipPastSemicolon()
{
    while (mCurrentToken != kTokenSemicolon && mCurrentToken != kTokenEOF)
        ReadToken();
    ReadToken();
}

/**
  \brief Takes a parse node from the free list.
  \return The node, of type kNodeNull with all operands cleared.
*/
// 0x83736590
cInputMapParser::tParseNode *cInputMapParser::NewParseNode()
{
#line 59
    XCORE_ASSERT(mFreeParseNodes != 0);
    tParseNode *node = mFreeParseNodes;
    mFreeParseNodes = node->Unary.Operand;

    memset(node, 0, sizeof(tParseNode));
    return node;
}

/**
  \brief Returns a parse tree to the free list: node and, recursively, its operands.
  \param node  The tree (NULL does nothing).
*/
// 0x83736600
void cInputMapParser::FreeParseNode(cInputMapParser::tParseNode *node)
{
    if (node == NULL)
        return;

    switch (node->Type)
    {
        case kNodeNull:
        case kNodeReference:
        case kNodeButton:
        case kNodeConfig:
        case kNodeConstant:
            break;

        // As in the original, pow and atan2 nodes free only their first operand (kNodePow is not
        // listed at all and asserts).
        case kNodeNeg:
        case kNodeNot:
        case kNodeAtan2:
        case kNodeAtan:
        case kNodeSin:
        case kNodeCos:
        case kNodeExp:
        case kNodeLog:
        case kNodeFloor:
        case kNodeCeil:
        case kNodeAbs:
        case kNodeSqrt:
        case kNodeMinRadian:
            FreeParseNode(node->Unary.Operand);
            break;

        case kNodeOr:
        case kNodeAnd:
        case kNodeGR:
        case kNodeGE:
        case kNodeLS:
        case kNodeLE:
        case kNodeEQ:
        case kNodeNE:
        case kNodeAdd:
        case kNodeSub:
        case kNodeMul:
        case kNodeDiv:
        case kNodeMax:
        case kNodeMin:
            FreeParseNode(node->Binary.Operand[0]);
            FreeParseNode(node->Binary.Operand[1]);
            break;

        case kNodeSelection:
            FreeParseNode(node->Trinary.Operand[0]);
            FreeParseNode(node->Trinary.Operand[1]);
            FreeParseNode(node->Trinary.Operand[2]);
            break;

        default:
#line 121
            XCORE_ASSERT(0);
            break;
    }

    node->Unary.Operand = mFreeParseNodes;
    mFreeParseNodes = node;
}

/**
  \brief The button of a button name: "button<n>" (any case), n a decimal number.
  \param name  The identifier.
  \return      n, or -1 when name is no button name (or n is out of range).
*/
// 0x83736760
int cInputMapParser::LookupButtonName(const char *name)
{
    if (xcore::strnicmp(name, "button", 6) == 0)
    {
        const char *digits = name + 6;
        if (IsDigit(*digits))
        {
            int button = *digits++ - '0';
            while (IsDigit(*digits))
                button = button * 10 + *digits++ - '0';

            // The original limits the number to the count of button registers
            // (kNumInputButtons * kButtonModifierNum), not to kNumInputButtons.
            if (!IsAlpha(*digits) && *digits != '_' && button < kNumInputButtons * kButtonModifierNum)
                return button;
        }
    }

    return -1;
}

/**
  \brief The modifier of a modifier name (any case): value, held, pressed, released or repeat.
  \param name  The identifier.
  \return      The modifier, or kButtonModifierNum when name is none of them.
*/
// 0x83736888
eButtonModifiers cInputMapParser::LookupModifierName(const char *name)
{
    if (xcore::stricmp(name, "value") == 0)
        return kButtonModifierValue;
    if (xcore::stricmp(name, "held") == 0)
        return kButtonModifierHeld;
    if (xcore::stricmp(name, "pressed") == 0)
        return kButtonModifierPressed;
    if (xcore::stricmp(name, "released") == 0)
        return kButtonModifierReleased;
    if (xcore::stricmp(name, "repeat") == 0)
        return kButtonModifierRepeat;
    return kButtonModifierNum;
}

/**
  \brief The configuration register of a configuration name (any case): "padtype", "arg<n>"
         (n < 4), "garg<n>" (n < 4) or "config<n>" (n < 23).
  \param name  The identifier.
  \return      The configuration register (0 to kNumConfigRegisters - 1), or -1 when name is no
               configuration name.
*/
// 0x83736948
int cInputMapParser::LookupConfigName(const char *name)
{
    if (xcore::stricmp(name, "padtype") == 0)
        return kConfigPadType;

    if (xcore::strnicmp(name, "arg", 3) == 0)
    {
        const char *digits = name + 3;
        if (IsDigit(*digits))
        {
            int arg = *digits++ - '0';
            while (IsDigit(*digits))
                arg = arg * 10 + *digits++ - '0';

            if (!IsAlpha(*digits) && *digits != '_' && arg < kNumConfigArgs)
                return kConfigArg + arg;
        }
    }

    if (xcore::strnicmp(name, "garg", 4) == 0)
    {
        const char *digits = name + 4;
        if (IsDigit(*digits))
        {
            int arg = *digits++ - '0';
            while (IsDigit(*digits))
                arg = arg * 10 + *digits++ - '0';

            if (!IsAlpha(*digits) && *digits != '_' && arg < kNumConfigGlobalArgs)
                return kConfigGlobalArg + arg;
        }
    }

    if (xcore::strnicmp(name, "config", 6) == 0)
    {
        const char *digits = name + 6;
        if (IsDigit(*digits))
        {
            int value = *digits++ - '0';
            while (IsDigit(*digits))
                value = value * 10 + *digits++ - '0';

            if (!IsAlpha(*digits) && *digits != '_' && value < kNumConfigValues)
                return kConfigValue + value;
        }
    }

    return -1;
}

/**
  \brief The named expression called name (any case).
  \return The identifier, or NULL when there is none.
*/
// 0x83736C80
cInputMapParser::tIdentifier *cInputMapParser::LookupIdentifierName(const char *name)
{
    for (int i = 0; i < mNumIdentifiers; i++)
    {
        if (xcore::stricmp(name, mIdentifiers[i].Name) == 0)
            return &mIdentifiers[i];
    }

    return NULL;
}

/**
  \brief The opcode register of configuration register config.
*/
// 0x83736D00
int cInputMapParser::ConfigToRegister(int config)
{
#line 237
    XCORE_ASSERT(config >= 0 && config < kNumConfigRegisters);
    return kFirstConfigRegister + config;
}

/**
  \brief The opcode register of button with modifier.
*/
// 0x83736D58
int cInputMapParser::ButtonToRegister(int button, int modifier)
{
#line 243
    XCORE_ASSERT(button >= 0 && button < kNumInputButtons);
    XCORE_ASSERT(modifier >= 0 && modifier < kButtonModifierNum);
    return kFirstButtonRegister + button * kButtonModifierNum + modifier;
}

/**
  \brief Reads the next token into mCurrentToken (its text into mTokenText, a constant's value
         into mTokenValue).

  White space and // comments are skipped, and so are the line directives the preprocessor writes
  at the start of a line ('# <line> "<file>"'), which set the file and line errors report.
*/
// 0x83736DD8
void cInputMapParser::ReadToken()
{
    int c;

    do
    {
        c = GetChar(0);
        if (c == '\n')
        {
            ReadChar();
            mIsLineStart = true;
            mLineNumber++;
        }
        else if (c == '#' && mIsLineStart)
        {
            ReadChar();
            while (IsSpace(GetChar(0)) && GetChar(0) != -1 && GetChar(0) != '\n')
                ReadChar();

            if (!IsDigit(GetChar(0)))
            {
                Error("malformed pre-processor line");
                while (GetChar(0) != '\n' && GetChar(0) != -1)
                    ReadChar();
            }
            else
            {
                mLineNumber = 0;
                while (IsDigit(GetChar(0)))
                {
                    mLineNumber = mLineNumber * 10 + GetChar(0) - '0';
                    ReadChar();
                }
                while (IsSpace(GetChar(0)) && GetChar(0) != -1 && GetChar(0) != '\n')
                    ReadChar();

                if (GetChar(0) != '"')
                {
                    Error("malformed pre-processor line");
                    while (GetChar(0) != '\n' && GetChar(0) != -1)
                        ReadChar();
                    c = ' ';
                }
                else
                {
                    ReadChar();

                    // The file name, up to the closing quote.
                    char *name = mFileName;
                    for (;;)
                    {
                        if (GetChar(0) == '\n' || GetChar(0) == -1)
                        {
                            Error("malformed pre-processor line");
                            break;
                        }
                        if (GetChar(0) == '"')
                            break;

                        if (name - mFileName < kMaxFileNameLength)
                            *name++ = GetChar(0);
                        ReadChar();
                    }
                    ReadChar();
                    *name = 0;

                    while (IsSpace(GetChar(0)) && GetChar(0) != -1 && GetChar(0) != '\n')
                        ReadChar();
                    if (GetChar(0) != '\n')
                    {
                        // (The original skips white space here, not the rest of the line.)
                        Error("malformed pre-processor line");
                        while (IsSpace(GetChar(0)) && GetChar(0) != -1 && GetChar(0) != '\n')
                            ReadChar();
                    }
                    else
                    {
                        ReadChar();
                    }

                    // The line after the directive (still at the start of a line).
                    c = GetChar(0);
                }
            }
        }
        else if (c == '/' && GetChar(1) == '/')
        {
            ReadChar();
            ReadChar();
            while (GetChar(0) != '\n' && GetChar(0) != -1)
                ReadChar();
            c = ' ';
            mIsLineStart = false;
        }
        else if (IsSpace(c))
        {
            ReadChar();
        }
    }
    while (IsSpace(c));

    mIsLineStart = false;
    c = GetChar(0);

    char *text = mTokenText;
    *text++ = c;

    if (c == -1)
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenEOF;
    }
    else if (c == '!')
    {
        ReadChar();
        c = GetChar(0);
        if (c == '=')
        {
            *text++ = c;
            ReadChar();
            *text = 0;
            mCurrentToken = kTokenNE;
        }
        else
        {
            *text = 0;
            mCurrentToken = kTokenNot;
        }
    }
    else if (c == '+')
    {
        ReadChar();
        c = GetChar(0);
        if (c == '+')
        {
            *text++ = c;
            ReadChar();
            *text = 0;
            Error("Operator '++' not defined.");
            mCurrentToken = kTokenError;
        }
        else
        {
            *text = 0;
            mCurrentToken = kTokenPlus;
        }
    }
    else if (c == '-')
    {
        // As in the original, "-+" (not "--") is the undefined operator here.
        ReadChar();
        c = GetChar(0);
        if (c == '+')
        {
            *text++ = c;
            ReadChar();
            *text = 0;
            Error("Operator '++' not defined.");
            mCurrentToken = kTokenError;
        }
        else
        {
            *text = 0;
            mCurrentToken = kTokenMinus;
        }
    }
    else if (c == '.')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenPeriod;
    }
    else if (c == '*')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenMul;
    }
    else if (c == '/')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenDiv;
    }
    else if (c == '=')
    {
        ReadChar();
        c = GetChar(0);
        if (c == '=')
        {
            *text++ = c;
            ReadChar();
            *text = 0;
            mCurrentToken = kTokenEQ;
        }
        else
        {
            *text = 0;
            mCurrentToken = kTokenAssign;
        }
    }
    else if (c == '<')
    {
        ReadChar();
        c = GetChar(0);
        if (c == '=')
        {
            *text++ = c;
            ReadChar();
            *text = 0;
            mCurrentToken = kTokenLE;
        }
        else
        {
            *text = 0;
            mCurrentToken = kTokenLS;
        }
    }
    else if (c == '>')
    {
        ReadChar();
        c = GetChar(0);
        if (c == '=')
        {
            *text++ = c;
            ReadChar();
            *text = 0;
            mCurrentToken = kTokenGE;
        }
        else
        {
            *text = 0;
            mCurrentToken = kTokenGR;
        }
    }
    else if (c == '&' && GetChar(1) == '&')
    {
        ReadChar();
        *text++ = GetChar(0);
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenAnd;
    }
    else if (c == '|' && GetChar(1) == '|')
    {
        ReadChar();
        *text++ = GetChar(0);
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenOr;
    }
    else if (c == '(')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenOpenBracket;
    }
    else if (c == ')')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenCloseBracket;
    }
    else if (c == ',')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenComma;
    }
    else if (c == '?')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenQuestion;
    }
    else if (c == ';')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenSemicolon;
    }
    else if (c == ':')
    {
        ReadChar();
        *text = 0;
        mCurrentToken = kTokenColon;
    }
    else if (IsAlpha(c))
    {
        // An identifier (letters, digits, '_'), or a function name. A text that is too long is
        // reported but read on regardless (as in the original, past the end of mTokenText).
        ReadChar();
        for (;;)
        {
            int ch = GetChar(0);
            if (!IsAlpha(ch) && !IsDigit(ch) && ch != '_')
                break;

            if (text - mTokenText >= kMaxTokenLength)
            {
                *text = 0;
                Error("Identifer exceeds 64 characters.");
                mCurrentToken = kTokenError;
            }
            *text++ = ch;
            ReadChar();
        }
        *text = 0;

        if (xcore::stricmp(mTokenText, "max") == 0)
            mCurrentToken = kTokenMax;
        else if (xcore::stricmp(mTokenText, "min") == 0)
            mCurrentToken = kTokenMin;
        else if (xcore::stricmp(mTokenText, "pow") == 0)
            mCurrentToken = kTokenPow;
        else if (xcore::stricmp(mTokenText, "atan2") == 0)
            mCurrentToken = kTokenAtan2;
        else if (xcore::stricmp(mTokenText, "atan") == 0)
            mCurrentToken = kTokenAtan;
        else if (xcore::stricmp(mTokenText, "sin") == 0)
            mCurrentToken = kTokenSin;
        else if (xcore::stricmp(mTokenText, "cos") == 0)
            mCurrentToken = kTokenCos;
        else if (xcore::stricmp(mTokenText, "exp") == 0)
            mCurrentToken = kTokenExp;
        else if (xcore::stricmp(mTokenText, "log") == 0)
            mCurrentToken = kTokenLog;
        else if (xcore::stricmp(mTokenText, "floor") == 0)
            mCurrentToken = kTokenFloor;
        else if (xcore::stricmp(mTokenText, "ceil") == 0)
            mCurrentToken = kTokenCeil;
        else if (xcore::stricmp(mTokenText, "abs") == 0)
            mCurrentToken = kTokenAbs;
        else if (xcore::stricmp(mTokenText, "sqrt") == 0)
            mCurrentToken = kTokenSqrt;
        else if (xcore::stricmp(mTokenText, "minradian") == 0)
            mCurrentToken = kTokenMinRadian;
        else
            mCurrentToken = kTokenIdent;
    }
    else if (IsDigit(c))
    {
        // A constant: digits [. digits] [(E|e) [-|+] digits] [f], read by sscanf.
        ReadChar();

        int ch;
        for (;;)
        {
            ch = GetChar(0);
            if (!IsDigit(ch))
                break;

            if (text - mTokenText >= kMaxTokenLength)
            {
                *text = 0;
                Error("Constant exceeds 64 characters.");
                mCurrentToken = kTokenError;
            }
            *text++ = ch;
            ReadChar();
        }

        if (ch == '.')
        {
            do
            {
                if (text - mTokenText >= kMaxTokenLength)
                {
                    *text = 0;
                    Error("Constant exceeds 64 characters.");
                    mCurrentToken = kTokenError;
                }
                *text++ = ch;
                ReadChar();
                ch = GetChar(0);
            }
            while (IsDigit(ch));
        }

        if (ch == 'E' || ch == 'e')
        {
            if (text - mTokenText >= kMaxTokenLength)
            {
                *text = 0;
                Error("Constant exceeds 64 characters.");
                mCurrentToken = kTokenError;
            }
            *text++ = ch;
            ReadChar();
            ch = GetChar(0);

            if (ch == '-' || ch == '+')
            {
                if (text - mTokenText >= kMaxTokenLength)
                {
                    *text = 0;
                    Error("Constant exceeds 64 characters.");
                    mCurrentToken = kTokenError;
                }
                *text++ = ch;
                ReadChar();
                ch = GetChar(0);
            }

            if (!IsDigit(ch))
            {
                *text = 0;
                Error("Malformed floating point constant.");
                mCurrentToken = kTokenError;
            }
            do
            {
                if (text - mTokenText >= kMaxTokenLength)
                {
                    *text = 0;
                    Error("Constant exceeds 64 characters.");
                    mCurrentToken = kTokenError;
                }
                *text++ = ch;
                ReadChar();
                ch = GetChar(0);
            }
            while (IsDigit(ch));
        }

        // A float suffix is skipped.
        if (ch == 'f')
            ReadChar();

        *text = 0;
        sscanf(mTokenText, "%f", &mTokenValue);
        mCurrentToken = kTokenConstant;
    }
    else
    {
        Error("Unexpected character in input '%c'", c);
        *text = 0;
        ReadChar();
        mCurrentToken = kTokenError;
    }
}

/**
  \brief Parses every statement of the file.
*/
// 0x83748A08
void cInputMapParser::ParseFile()
{
    ReadToken();
    while (mCurrentToken != kTokenEOF)
        ParseStatement();
#line 700
    XCORE_ASSERT(mErrorFlag == 0);
}

/**
  \brief Parses one statement, "name = expression;", into a new identifier (mCurrentIdentifier
         while its expression is parsed); after an error the statement is skipped.
*/
// 0x83747EB0
void cInputMapParser::ParseStatement()
{
    if (mCurrentToken != kTokenIdent)
    {
        Error("Expected identifier in statement.");
        SkipPastSemicolon();
        return;
    }

    if (LookupButtonName(GetTokenText()) >= 0)
    {
        Error("Button name used as identifier '%s'", GetTokenText());
        SkipPastSemicolon();
        return;
    }

    if (LookupConfigName(GetTokenText()) >= 0)
    {
        Error("Config name used as identifier '%s'", GetTokenText());
        SkipPastSemicolon();
        return;
    }

    if (LookupIdentifierName(GetTokenText()) != NULL)
    {
        Error("Duplicate identifier name '%s'", GetTokenText());
        SkipPastSemicolon();
        return;
    }

#line 733
    XCORE_ASSERT(mNumIdentifiers < arraysize(mIdentifiers));
    tIdentifier *ident = &mIdentifiers[mNumIdentifiers];
    mCurrentIdentifier = ident;
    strcpy(ident->Name, GetTokenText());

    ReadToken();
    if (mCurrentToken != kTokenAssign)
    {
        Error("Expected '=' in statement.");
        SkipPastSemicolon();
        return;
    }
    ReadToken();

    ident->Expression = ParseExpression();
    if (ident->Expression == NULL)
    {
        SkipPastSemicolon();
        return;
    }

    if (mCurrentToken != kTokenSemicolon)
    {
        Error("Expected ';' to end statement.");
        SkipPastSemicolon();
        return;
    }
    ReadToken();

    // Only a complete statement defines the identifier.
    mNumIdentifiers++;
}

/**
  \brief Parses an expression: or-expression [? expression : expression]. A constant condition
         selects its expression now.
  \return The parse tree, or NULL after an error.
*/
// 0x83747780
cInputMapParser::tParseNode *cInputMapParser::ParseExpression()
{
    tParseNode *cond = ParseOr();
    if (cond == NULL)
        return NULL;

    if (mCurrentToken != kTokenQuestion)
        return cond;
    ReadToken();

    tParseNode *op1 = ParseExpression();
    if (op1 == NULL)
    {
        FreeParseNode(cond);
        return NULL;
    }

    if (mCurrentToken != kTokenColon)
    {
        Error("Expected ':' in expression\n");
        FreeParseNode(cond);
        FreeParseNode(op1);
        return NULL;
    }
    ReadToken();

    tParseNode *op2 = ParseExpression();
    if (op2 == NULL)
    {
        FreeParseNode(cond);
        FreeParseNode(op1);
        return NULL;
    }

    if (cond->Type == kNodeConstant)
    {
        // (The original does not free the constant condition.)
        if (cond->Constant.Value != 0)
        {
            FreeParseNode(op2);
            return op1;
        }
        else
        {
            FreeParseNode(op1);
            return op2;
        }
    }

    tParseNode *node = NewParseNode();
    node->Type = kNodeSelection;
    node->Trinary.Operand[0] = cond;
    node->Trinary.Operand[1] = op1;
    node->Trinary.Operand[2] = op2;
    return node;
}

/**
  \brief Parses and-expression { || and-expression }. Constant operands are folded: once one is
         true the rest is parsed and dropped, and the result is 1.
  \return The parse tree, or NULL after an error.
*/
// 0x83746B70
cInputMapParser::tParseNode *cInputMapParser::ParseOr()
{
    tParseNode *op0 = ParseAnd();
    if (op0 == NULL)
        return NULL;

    bool isTrue = false;
    if (op0->Type == kNodeConstant && op0->Constant.Value != 0)
        isTrue = true;

    while (mCurrentToken == kTokenOr)
    {
        ReadToken();

        tParseNode *op1 = ParseAnd();
        if (op1 == NULL)
        {
            FreeParseNode(op0);
            return NULL;
        }

        if (isTrue)
        {
            op0->Constant.Value = 1.0f;
            FreeParseNode(op1);
        }
        else if (op1->Type == kNodeConstant)
        {
            if (op1->Constant.Value != 0)
            {
                // x || true is true.
                op1->Constant.Value = 1.0f;
                isTrue = true;
                FreeParseNode(op0);
                op0 = op1;
            }
            else
            {
                // x || false is x.
                FreeParseNode(op1);
            }
        }
        else if (op0->Type == kNodeConstant)
        {
            // false || x is x.
#line 864
            XCORE_ASSERT(op0->Constant.Value == 0);
            FreeParseNode(op0);
            op0 = op1;
        }
        else
        {
            tParseNode *node = NewParseNode();
            node->Type = kNodeOr;
            node->Binary.Operand[0] = op0;
            node->Binary.Operand[1] = op1;
            op0 = node;
        }
    }

    return op0;
}

/**
  \brief Parses compare-expression { && compare-expression }. Constant operands are folded: once
         one is false the rest is parsed and dropped.
  \return The parse tree, or NULL after an error.
*/
// 0x837449C0
cInputMapParser::tParseNode *cInputMapParser::ParseAnd()
{
    tParseNode *op0 = ParseCompare();
    if (op0 == NULL)
        return NULL;

    bool isFalse = false;
    if (op0->Type == kNodeConstant && op0->Constant.Value == 0)
        isFalse = true;

    while (mCurrentToken == kTokenAnd)
    {
        ReadToken();

        tParseNode *op1 = ParseCompare();
        if (op1 == NULL)
        {
            FreeParseNode(op0);
            return NULL;
        }

        if (isFalse)
        {
            FreeParseNode(op1);
        }
        else if (op1->Type == kNodeConstant)
        {
            if (op1->Constant.Value == 0)
            {
                // x && false is false.
                isFalse = true;
                FreeParseNode(op0);
                op0 = op1;
            }
            else
            {
                // x && true is x (1 when x is a constant).
                FreeParseNode(op1);
                if (op0->Type == kNodeConstant)
                    op0->Constant.Value = 1.0f;
            }
        }
        else if (op0->Type == kNodeConstant)
        {
            // true && x is x.
#line 923
            XCORE_ASSERT(op0->Constant.Value != 0);
            FreeParseNode(op0);
            op0 = op1;
        }
        else
        {
            tParseNode *node = NewParseNode();
            node->Type = kNodeAnd;
            node->Binary.Operand[0] = op0;
            node->Binary.Operand[1] = op1;
            op0 = node;
        }
    }

    return op0;
}

/**
  \brief Parses sum-expression { (< | <= | >= | > | == | !=) sum-expression }; a comparison of
         two constants is folded to 1 or 0.
  \return The parse tree, or NULL after an error.
*/
// 0x837438C8
cInputMapParser::tParseNode *cInputMapParser::ParseCompare()
{
    tParseNode *op0 = ParseSum();
    if (op0 == NULL)
        return NULL;

    for (;;)
    {
        eNodeType type;
        switch (mCurrentToken)
        {
            case kTokenLS:
                type = kNodeLS;
                break;
            case kTokenLE:
                type = kNodeLE;
                break;
            case kTokenGE:
                type = kNodeGE;
                break;
            case kTokenGR:
                type = kNodeGR;
                break;
            case kTokenEQ:
                type = kNodeEQ;
                break;
            case kTokenNE:
                type = kNodeNE;
                break;
            default:
                return op0;
        }
        ReadToken();

        tParseNode *op1 = ParseSum();
        if (op1 == NULL)
        {
            FreeParseNode(op0);
            return NULL;
        }

        if (op0->Type == kNodeConstant && op1->Type == kNodeConstant)
        {
            switch (type)
            {
                case kNodeLS:
                    op0->Constant.Value = op0->Constant.Value < op1->Constant.Value;
                    break;
                case kNodeLE:
                    op0->Constant.Value = op0->Constant.Value <= op1->Constant.Value;
                    break;
                case kNodeGE:
                    op0->Constant.Value = op0->Constant.Value >= op1->Constant.Value;
                    break;
                case kNodeGR:
                    op0->Constant.Value = op0->Constant.Value > op1->Constant.Value;
                    break;
                case kNodeEQ:
                    op0->Constant.Value = op0->Constant.Value == op1->Constant.Value;
                    break;
                case kNodeNE:
                    op0->Constant.Value = op0->Constant.Value != op1->Constant.Value;
                    break;
                default:
#line 1004
                    XCORE_ASSERT(0);
                    break;
            }
            FreeParseNode(op1);
        }
        else
        {
            tParseNode *node = NewParseNode();
            node->Type = type;
            node->Binary.Operand[0] = op0;
            node->Binary.Operand[1] = op1;
            op0 = node;
        }
    }
}

/**
  \brief Parses product-expression { (+ | -) product-expression }. Constants are gathered into
         one constant node: the first constant operand after the first term is added as a
         (negated, for -) constant, and later constants are folded into it.
  \return The parse tree, or NULL after an error.
*/
// 0x837420E8
cInputMapParser::tParseNode *cInputMapParser::ParseSum()
{
    tParseNode *left = ParseProduct();
    if (left == NULL)
        return NULL;

    tParseNode *constant = NULL;
    if (left->Type == kNodeConstant)
        constant = left;

    for (;;)
    {
        eNodeType type;
        switch (mCurrentToken)
        {
            case kTokenPlus:
                type = kNodeAdd;
                break;
            case kTokenMinus:
                type = kNodeSub;
                break;
            default:
                return left;
        }
        ReadToken();

        tParseNode *right = ParseProduct();
        if (right == NULL)
        {
            FreeParseNode(left);
            return NULL;
        }

        if (right->Type == kNodeConstant)
        {
            if (constant != NULL)
            {
                switch (type)
                {
                    case kNodeAdd:
                        constant->Constant.Value += right->Constant.Value;
                        break;
                    case kNodeSub:
                        constant->Constant.Value -= right->Constant.Value;
                        break;
                    default:
#line 1067
                        XCORE_ASSERT(0);
                        break;
                }
                FreeParseNode(right);
            }
            else
            {
                constant = right;
                if (type == kNodeSub)
                    right->Constant.Value = -right->Constant.Value;

                tParseNode *node = NewParseNode();
                node->Type = kNodeAdd;
                node->Binary.Operand[0] = left;
                node->Binary.Operand[1] = right;
                left = node;
            }
        }
        else
        {
            tParseNode *node = NewParseNode();
            node->Type = type;
            node->Binary.Operand[0] = left;
            node->Binary.Operand[1] = right;
            left = node;
        }
    }
}

/**
  \brief Parses term { (* | /) term }. Constants are gathered as in ParseSum: the first constant
         operand after the first term is multiplied in (as its reciprocal, for /), and later
         constants are folded into it.
  \return The parse tree, or NULL after an error.
*/
// 0x83740CD8
cInputMapParser::tParseNode *cInputMapParser::ParseProduct()
{
    tParseNode *left = ParseTerm();
    if (left == NULL)
        return NULL;

    tParseNode *constant = NULL;
    if (left->Type == kNodeConstant)
        constant = left;

    for (;;)
    {
        eNodeType type;
        switch (mCurrentToken)
        {
            case kTokenMul:
                type = kNodeMul;
                break;
            case kTokenDiv:
                type = kNodeDiv;
                break;
            default:
                return left;
        }
        ReadToken();

        tParseNode *right = ParseTerm();
        if (right == NULL)
        {
            FreeParseNode(left);
            return NULL;
        }

        if (right->Type == kNodeConstant)
        {
            if (constant != NULL)
            {
                switch (type)
                {
                    case kNodeMul:
                        constant->Constant.Value *= right->Constant.Value;
                        break;
                    case kNodeDiv:
                        constant->Constant.Value /= right->Constant.Value;
                        break;
                    default:
#line 1141
                        XCORE_ASSERT(0);
                        break;
                }
                FreeParseNode(right);
            }
            else
            {
                constant = right;
                if (type == kNodeDiv)
                    right->Constant.Value = 1.0f / right->Constant.Value;

                tParseNode *node = NewParseNode();
                node->Type = kNodeMul;
                node->Binary.Operand[0] = left;
                node->Binary.Operand[1] = right;
                left = node;
            }
        }
        else
        {
            tParseNode *node = NewParseNode();
            node->Type = type;
            node->Binary.Operand[0] = left;
            node->Binary.Operand[1] = right;
            left = node;
        }
    }
}

/**
  \brief Parses a term: button[.modifier], configuration name, identifier[.modifier], constant,
         + term, - term, ! term, ( expression ) or a function call. Negation and not of a
         constant are folded, and a reference to a constant expression is the constant.
  \return The parse tree, or NULL after an error.
*/
// 0x8373BC00
cInputMapParser::tParseNode *cInputMapParser::ParseTerm()
{
    switch (mCurrentToken)
    {
        case kTokenIdent:
        {
            int button = LookupButtonName(GetTokenText());
            if (button >= 0)
            {
                eButtonModifiers modifier = kButtonModifierDefault;
                ReadToken();
                if (mCurrentToken == kTokenPeriod)
                {
                    ReadToken();
                    if (mCurrentToken != kTokenIdent)
                    {
                        Error("Expected modifier after button.");
                        return NULL;
                    }

                    modifier = LookupModifierName(GetTokenText());
                    if (modifier == kButtonModifierNum)
                    {
                        Error("Illegal modifier on button: %s.", GetTokenText());
                        return NULL;
                    }
                    ReadToken();
                }

                tParseNode *node = NewParseNode();
                node->Type = kNodeButton;
                node->Button.Number = button;
                node->Button.Modifier = modifier;
                return node;
            }

            int config = LookupConfigName(GetTokenText());
            if (config >= 0)
            {
                ReadToken();
                tParseNode *node = NewParseNode();
                node->Type = kNodeConfig;
                node->Config.Number = config;
                return node;
            }

            tIdentifier *ident = LookupIdentifierName(GetTokenText());
            if (ident != NULL)
            {
                ReadToken();
                if (ident == mCurrentIdentifier)
                {
                    Error("Recursive identifier definition.");
                    return NULL;
                }

                eButtonModifiers modifier = kButtonModifierDefault;
                if (mCurrentToken == kTokenPeriod)
                {
                    ReadToken();
                    if (mCurrentToken != kTokenIdent)
                    {
                        Error("Expected modifier after button.");
                        return NULL;
                    }

                    modifier = LookupModifierName(GetTokenText());
                    if (modifier == kButtonModifierNum)
                    {
                        Error("Illegal modifier on reference: %s.", GetTokenText());
                        return NULL;
                    }
                    ReadToken();
                }

                if (ident->Expression->Type == kNodeConstant)
                {
                    tParseNode *node = NewParseNode();
                    node->Type = kNodeConstant;
                    node->Constant.Value = ident->Expression->Constant.Value;
                    return node;
                }

                tParseNode *node = NewParseNode();
                node->Type = kNodeReference;
                node->Reference.Ident = ident;
                node->Reference.Modifier = modifier;
                return node;
            }

            Error("Unexpected identifier: '%s'", GetTokenText());
            return NULL;
        }

        case kTokenConstant:
        {
            tParseNode *node = NewParseNode();
            node->Type = kNodeConstant;
            node->Constant.Value = GetTokenValue();
            ReadToken();
            return node;
        }

        case kTokenPlus:
            ReadToken();
            return ParseTerm();

        case kTokenMinus:
        {
            ReadToken();
            tParseNode *operand = ParseTerm();
            if (operand == NULL)
                return NULL;

            if (operand->Type == kNodeConstant)
            {
                operand->Constant.Value = -operand->Constant.Value;
                return operand;
            }

            tParseNode *node = NewParseNode();
            node->Type = kNodeNeg;
            node->Unary.Operand = operand;
            return node;
        }

        case kTokenNot:
        {
            ReadToken();
            tParseNode *operand = ParseTerm();
            if (operand == NULL)
                return NULL;

            if (operand->Type == kNodeConstant)
            {
                operand->Constant.Value = operand->Constant.Value == 0;
                return operand;
            }

            tParseNode *node = NewParseNode();
            node->Type = kNodeNot;
            node->Unary.Operand = operand;
            return node;
        }

        case kTokenOpenBracket:
        {
            ReadToken();
            tParseNode *node = ParseExpression();
            if (mCurrentToken != kTokenCloseBracket)
            {
                Error("Expected ')' in expression");
                FreeParseNode(node);
                return NULL;
            }
            ReadToken();
            return node;
        }

        case kTokenMax:
            ReadToken();
            return ParseBinaryFunc(kNodeMax);
        case kTokenMin:
            ReadToken();
            return ParseBinaryFunc(kNodeMin);
        case kTokenPow:
            ReadToken();
            return ParseBinaryFunc(kNodePow);
        case kTokenAtan2:
            ReadToken();
            return ParseBinaryFunc(kNodeAtan2);
        case kTokenAtan:
            ReadToken();
            return ParseUnaryFunc(kNodeAtan);
        case kTokenSin:
            ReadToken();
            return ParseUnaryFunc(kNodeSin);
        case kTokenCos:
            ReadToken();
            return ParseUnaryFunc(kNodeCos);
        case kTokenExp:
            ReadToken();
            return ParseUnaryFunc(kNodeExp);
        case kTokenLog:
            ReadToken();
            return ParseUnaryFunc(kNodeLog);
        case kTokenFloor:
            ReadToken();
            return ParseUnaryFunc(kNodeFloor);
        case kTokenCeil:
            ReadToken();
            return ParseUnaryFunc(kNodeCeil);
        case kTokenAbs:
            ReadToken();
            return ParseUnaryFunc(kNodeAbs);
        case kTokenSqrt:
            ReadToken();
            return ParseUnaryFunc(kNodeSqrt);
        case kTokenMinRadian:
            ReadToken();
            return ParseUnaryFunc(kNodeMinRadian);

        default:
#line 1380
            XCORE_ASSERT(0);
            break;
    }

    Error("Expected term in expression");
    return NULL;
}

/**
  \brief Parses the arguments of a two-argument function, "( expression , expression )"; two
         constant arguments are folded.
  \param type  The function (kNodeMax, kNodeMin, kNodePow or kNodeAtan2).
  \return The parse tree, or NULL after an error.
*/
// 0x83738280
cInputMapParser::tParseNode *cInputMapParser::ParseBinaryFunc(cInputMapParser::eNodeType type)
{
    if (mCurrentToken != kTokenOpenBracket)
    {
        Error("Expected '(' in expression");
        return NULL;
    }
    ReadToken();

    tParseNode *op0 = ParseExpression();
    if (op0 == NULL)
        return NULL;

    if (mCurrentToken != kTokenComma)
    {
        Error("Expected ',' in expression");
        FreeParseNode(op0);
        return NULL;
    }
    ReadToken();

    // (The original does not free op0 when the second argument fails.)
    tParseNode *op1 = ParseExpression();
    if (op1 == NULL)
        return NULL;

    if (mCurrentToken != kTokenCloseBracket)
    {
        Error("Expected ')' in expression");
        FreeParseNode(op0);
        FreeParseNode(op1);
        return NULL;
    }
    ReadToken();

    if (op0->Type == kNodeConstant && op1->Type == kNodeConstant)
    {
        switch (type)
        {
            case kNodeMin:
                op0->Constant.Value = rw::math::vpu::Min(op0->Constant.Value, op1->Constant.Value);
                break;
            case kNodeMax:
                op0->Constant.Value = rw::math::vpu::Max(op0->Constant.Value, op1->Constant.Value);
                break;
            case kNodePow:
                op0->Constant.Value = rw::math::vpu::Pow(rw::math::vpu::VecFloat(op0->Constant.Value),
                                                         rw::math::vpu::VecFloat(op1->Constant.Value));
                break;
            case kNodeAtan2:
                op0->Constant.Value = static_cast<float>(atan2(op0->Constant.Value, op1->Constant.Value));
                break;
            default:
#line 1438
                XCORE_ASSERT(0);
                break;
        }
        FreeParseNode(op1);
        return op0;
    }

    tParseNode *node = NewParseNode();
    node->Type = type;
    node->Binary.Operand[0] = op0;
    node->Binary.Operand[1] = op1;
    return node;
}

/**
  \brief Parses the argument of a one-argument function, "( expression )"; a constant argument is
         folded.
  \param type  The function (kNodeAtan to kNodeMinRadian).
  \return The parse tree, or NULL after an error.
*/
// 0x837384F0
cInputMapParser::tParseNode *cInputMapParser::ParseUnaryFunc(cInputMapParser::eNodeType type)
{
    if (mCurrentToken != kTokenOpenBracket)
    {
        Error("Expected '(' in expression");
        return NULL;
    }
    ReadToken();

    tParseNode *op = ParseExpression();
    if (op == NULL)
        return NULL;

    if (mCurrentToken != kTokenCloseBracket)
    {
        Error("Expected ')' in expression");
        FreeParseNode(op);
        return NULL;
    }
    ReadToken();

    if (op->Type == kNodeConstant)
    {
        switch (type)
        {
            case kNodeAtan:
                op->Constant.Value = rw::math::vpu::ATan(rw::math::vpu::VecFloat(op->Constant.Value));
                break;
            case kNodeSin:
                op->Constant.Value = rw::math::vpu::Sin(rw::math::vpu::VecFloat(op->Constant.Value));
                break;
            case kNodeCos:
                op->Constant.Value = rw::math::vpu::Cos(rw::math::vpu::VecFloat(op->Constant.Value));
                break;
            // The original asserts after folding exp and log.
            case kNodeExp:
                op->Constant.Value = rw::math::vpu::Exp(rw::math::vpu::VecFloat(op->Constant.Value));
#line 1490
                XCORE_ASSERT(0);
                break;
            case kNodeLog:
                op->Constant.Value = rw::math::vpu::Log(rw::math::vpu::VecFloat(op->Constant.Value));
#line 1495
                XCORE_ASSERT(0);
                break;
            case kNodeFloor:
                op->Constant.Value = rw::math::vpu::Floor(rw::math::vpu::VecFloat(op->Constant.Value));
                break;
            case kNodeCeil:
                op->Constant.Value = rw::math::vpu::Ceil(rw::math::vpu::VecFloat(op->Constant.Value));
                break;
            case kNodeAbs:
                op->Constant.Value = rw::math::vpu::Abs(op->Constant.Value);
                break;
            case kNodeSqrt:
                op->Constant.Value = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(op->Constant.Value));
                break;
            case kNodeMinRadian:
                op->Constant.Value = Math::MinRadian(op->Constant.Value);
                break;
            default:
#line 1519
                XCORE_ASSERT(0);
                break;
        }
        return op;
    }

    tParseNode *node = NewParseNode();
    node->Type = type;
    node->Unary.Operand = op;
    return node;
}

/**
  \brief Compiles the statement id into an opcode program that leaves its value in register 0
         and ends with kInputOpCodeEnd.
  \param id               The statement's name.
  \param codes            The opcode buffer.
  \param clen             Its length, in opcodes.
  \param defaultModifier  The modifier of button references without one (kButtonModifierDefault
                          leaves it to cInputExec).
  \return The number of opcodes written, or -1 after an error.
*/
// 0x83740ED8
int cInputMapParser::CompileStatement(const char *id, tInputOpCode *codes, int clen, eButtonModifiers defaultModifier)
{
    tIdentifier *ident = LookupIdentifierName(id);
    if (ident == NULL)
    {
        Error("unknown identifier '%s'\n", id);
        return -1;
    }

    int reg = 0;
    int len = CompileParseNode(ident->Expression, reg, codes, clen, defaultModifier);

    // (The original does not check len for an error here.)
    codes += len;
    clen -= len;
    if (clen < 1)
    {
        Error("opcode buffer overflow");
        return -1;
    }

    codes->Base.opcode = kInputOpCodeEnd;
    codes->Base.pad = 0;
    return len + 1;
}

/**
  \brief Compiles the parse tree node into opcodes that leave its value in register reg.
  \param node             The tree.
  \param reg              The output register; -1 lets the node choose: a button or configuration
                          value is then read from its own register, without code, and other nodes
                          take a free temporary register.
  \param codes            Where the opcodes go.
  \param clen             The opcodes left in the buffer.
  \param defaultModifier  The modifier of button references without one.
  \return The number of opcodes written, or -1 after an error.
*/
// 0x8373C278
int cInputMapParser::CompileParseNode(cInputMapParser::tParseNode *node, int &reg, tInputOpCode *codes, int clen, eButtonModifiers defaultModifier)
{
    switch (node->Type)
    {
        case kNodeConstant:
            GetOutputRegister(reg);
            if (reg < 0)
            {
                Error("failed to allocate temporary register");
                return -1;
            }
            if (clen < 2)
            {
                Error("opcode buffer overflow");
                return -1;
            }
#line 1576
            XCORE_ASSERT(IsOutputRegister(reg));

            // The value follows the load opcode.
            codes[0].Load.opcode = kInputOpCodeLoad;
            codes[0].Load.dest = reg;
            codes[0].Load.pad = 0;
            codes[1].Float.value = node->Constant.Value;
            return 2;

        case kNodeReference:
        {
            // The referenced expression, compiled in place with the reference's modifier.
            eButtonModifiers modifier = node->Reference.Modifier;
            if (modifier == kButtonModifierDefault)
                modifier = defaultModifier;
            return CompileParseNode(node->Reference.Ident->Expression, reg, codes, clen, modifier);
        }

        case kNodeButton:
        {
            eButtonModifiers modifier = node->Button.Modifier;
            if (modifier == kButtonModifierDefault)
                modifier = defaultModifier;
            int buttonReg = ButtonToRegister(node->Button.Number, modifier);

            if (reg == -1)
            {
                reg = buttonReg;
                return 0;
            }
            if (clen < 1)
            {
                Error("opcode buffer overflow");
                return -1;
            }
#line 1609
            XCORE_ASSERT(IsOutputRegister(reg));

            codes->Unary.opcode = kInputOpCodeMove;
            codes->Unary.dest = reg;
            codes->Unary.operand = buttonReg;
            codes->Unary.pad = 0;
            return 1;
        }

        case kNodeConfig:
            if (reg == -1)
            {
                reg = ConfigToRegister(node->Config.Number);
                return 0;
            }
            if (clen < 1)
            {
                Error("opcode buffer overflow");
                return -1;
            }
#line 1628
            XCORE_ASSERT(IsOutputRegister(reg));

            codes->Unary.opcode = kInputOpCodeMove;
            codes->Unary.dest = reg;
            codes->Unary.operand = ConfigToRegister(node->Config.Number);
            codes->Unary.pad = 0;
            return 1;

        case kNodeSelection:
        {
            // condition; branch-if-false over the first expression; first expression; branch
            // over the second expression; second expression.
            int treg = -1;
            int condLen = CompileParseNode(node->Trinary.Operand[0], treg, codes, clen, defaultModifier);
            if (condLen < 0)
                return -1;

            codes += condLen;
            clen -= condLen;
            if (clen < 1)
            {
                Error("opcode buffer overflow");
                return -1;
            }

            tInputOpCode *branchFalse = codes;
            branchFalse->Branch.opcode = kInputOpCodeBranchFalse;
            branchFalse->Branch.operand = treg;
            FreeOutputRegister(treg);

            int len1 = CompileParseNode(node->Trinary.Operand[1], reg, codes + 1, clen - 1, defaultModifier);
            if (len1 < 0)
                return -1;
            if (len1 + 1 >= kBranchOffsetRange)
            {
                Error("branch offset overflow");
                return -1;
            }
            branchFalse->Branch.offset = len1 + 1;

            codes += len1 + 1;
            clen -= len1 + 1;
            if (clen < 1)
            {
                Error("opcode buffer overflow");
                return -1;
            }

            tInputOpCode *branch = codes;
            branch->Branch.opcode = kInputOpCodeBranch;
            branch->Branch.operand = 0;

            int len2 = CompileParseNode(node->Trinary.Operand[2], reg, codes + 1, clen - 1, defaultModifier);
            if (len2 < 0)
                return -1;
            if (len2 >= kBranchOffsetRange)
            {
                Error("branch offset overflow");
                return -1;
            }
            branch->Branch.offset = len2;

            return condLen + 1 + len1 + 1 + len2;
        }

        case kNodeOr:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeOr, defaultModifier);
        case kNodeAnd:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeAnd, defaultModifier);
        case kNodeGR:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeGR, defaultModifier);
        case kNodeGE:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeGE, defaultModifier);
        case kNodeLS:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeLS, defaultModifier);
        case kNodeLE:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeLE, defaultModifier);
        case kNodeEQ:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeEQ, defaultModifier);
        case kNodeNE:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeNE, defaultModifier);
        case kNodeAdd:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeAdd, defaultModifier);
        case kNodeSub:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeSub, defaultModifier);
        case kNodeMul:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeMul, defaultModifier);
        case kNodeDiv:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeDiv, defaultModifier);
        case kNodeMax:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeMax, defaultModifier);
        case kNodeMin:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeMin, defaultModifier);
        case kNodePow:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodePow, defaultModifier);
        case kNodeAtan2:
            return CompileBinaryNode(node, reg, codes, clen, kInputOpCodeAtan2, defaultModifier);
        case kNodeAtan:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeAtan, defaultModifier);
        case kNodeSin:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeSin, defaultModifier);
        case kNodeCos:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeCos, defaultModifier);
        case kNodeExp:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeExp, defaultModifier);
        case kNodeLog:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeLog, defaultModifier);
        case kNodeFloor:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeFloor, defaultModifier);
        case kNodeCeil:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeCeil, defaultModifier);
        case kNodeAbs:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeAbs, defaultModifier);
        case kNodeSqrt:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeSqrt, defaultModifier);
        case kNodeMinRadian:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeMinRadian, defaultModifier);
        case kNodeNeg:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeNeg, defaultModifier);
        case kNodeNot:
            return CompileUnaryNode(node, reg, codes, clen, kInputOpCodeNot, defaultModifier);

        default:
#line 1771
            XCORE_ASSERT(0);
            return -1;
    }
}

/**
  \brief Compiles a two-operand node: both operands into temporary registers, then opcode.
  \param opcode  The operation.
  \return The number of opcodes written, or -1 after an error.
*/
// 0x83738860
int cInputMapParser::CompileBinaryNode(cInputMapParser::tParseNode *node, int &reg, tInputOpCode *codes, int clen, eInputOpCodes opcode, eButtonModifiers defaultModifier)
{
    int treg0 = -1;
    int len0 = CompileParseNode(node->Binary.Operand[0], treg0, codes, clen, defaultModifier);
    if (len0 < 0)
        return -1;
    codes += len0;
    clen -= len0;

    int treg1 = -1;
    int len1 = CompileParseNode(node->Binary.Operand[1], treg1, codes, clen, defaultModifier);
    if (len1 < 0)
        return -1;
    codes += len1;
    clen -= len1;

    // The operands' registers are free again before the result's is taken, so it may be one of
    // them.
    FreeOutputRegister(treg1);
    FreeOutputRegister(treg0);
    GetOutputRegister(reg);
    if (reg < 0)
    {
        Error("failed to allocate temporary register");
        return -1;
    }

    if (clen < 1)
    {
        Error("opcode buffer overflow");
        return -1;
    }
#line 1808
    XCORE_ASSERT(IsOutputRegister(reg));

    codes->Binary.opcode = opcode;
    codes->Binary.dest = reg;
    codes->Binary.operand1 = treg0;
    codes->Binary.operand2 = treg1;
    return len0 + len1 + 1;
}

/**
  \brief Compiles a one-operand node: the operand into a temporary register, then opcode.
  \param opcode  The operation.
  \return The number of opcodes written, or -1 after an error.
*/
// 0x83738A08
int cInputMapParser::CompileUnaryNode(cInputMapParser::tParseNode *node, int &reg, tInputOpCode *codes, int clen, eInputOpCodes opcode, eButtonModifiers defaultModifier)
{
    int treg = -1;
    int len = CompileParseNode(node->Unary.Operand, treg, codes, clen, defaultModifier);
    if (len < 0)
        return -1;
    codes += len;
    clen -= len;

    FreeOutputRegister(treg);
    GetOutputRegister(reg);
    if (reg < 0)
    {
        Error("failed to allocate temporary register");
        return -1;
    }

    if (clen < 1)
    {
        Error("opcode buffer overflow");
        return -1;
    }
#line 1840
    XCORE_ASSERT(IsOutputRegister(reg));

    codes->Unary.opcode = opcode;
    codes->Unary.dest = reg;
    codes->Unary.operand = treg;
    codes->Unary.pad = 0;
    return len + 1;
}

/**
  \brief Loads the map file fn with the files it includes into one new buffer, without comments,
         with line directives for the parser. fn's path (up to the last '/') is the path of the
         included files.
  \param fn    The file, relative to the data folder.
  \param size  Receives the length of the text.
  \return The text (new[] from the system category; not terminated).
*/
// 0x83746CF8
char *cInputPreProcessor::LoadFileSize(const char *fn, int *size)
{
    char fileName[32];
    char path[128];

    mOutputLen = kOutputStartSize;
    mOutputTop = 0;
    mOutputBuf = new (kMemCategory_System, "cInputPreProcessor buffer", EA::Allocator::MEM_PERM) char[kOutputStartSize];

    const char *s = strrchr(fn, '/');
    if (s != NULL)
    {
        s++;
        unsigned int pathlen = s - fn;

#line 1873
        XCORE_ASSERT(pathlen < sizeof(path));
        XCORE_ASSERT(strlen(s) < sizeof(fileName));

        strncpy(path, fn, pathlen);
        path[pathlen] = 0;
        strcpy(fileName, s);
    }
    else
    {
#line 1882
        XCORE_ASSERT(strlen(fn) < sizeof(fileName));

        path[0] = 0;
        strcpy(fileName, fn);
    }

    ReadFile(path, fileName);

    char *buf = new (kMemCategory_System, "cInputPreProcessor buffer", EA::Allocator::MEM_PERM) char[mOutputTop];
    memcpy(buf, mOutputBuf, mOutputTop);
    delete mOutputBuf;      // scalar delete, as in the binary
    mOutputBuf = NULL;

    *size = mOutputTop;
    return buf;
}

/**
  \brief Copies the file data\<path><fn> to the output: a line directive, then its lines.
*/
// 0x83744B50
void cInputPreProcessor::ReadFile(const char *path, const char *fn)
{
    char name[kPreProcessPathSize];
    char fullpath[256];
    int size;
    tInputSource isrc;

    sprintf(name, "%s%s", path, fn);

    size = 0;
    sprintf(fullpath, "%s%s", "data\\", name);
    xcore::XAllocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    isrc.Data = static_cast<const char *>(fileLoader.SyncLoad(fullpath, reinterpret_cast<unsigned int *>(&size), EA::Allocator::MEM_PERM, 16,
                                                              &allocator.GetCoreAllocator(kMemCategory_System)));
    isrc.DataLen = size;
#line 1912
    XCORE_ASSERT_MSG(isrc.Data, "%s was not found\n", fullpath);

    isrc.ReadPtr = isrc.Data;
    isrc.LineNumber = 1;
    ReadChar(isrc);

    WriteTagLine(1, name);
    while (CopyLine(isrc, path, fn))
    {
    }

    delete[] isrc.Data;
}

/**
  \brief Copies one line of isrc to the output: leading white space, then a preprocessor
         command (#...), a comment (replaced, see SkipCppComment and SkipCComment) or the text up
         to and including the end of the line.
  \return Whether isrc has more characters.
*/
// 0x83743BF8
bool cInputPreProcessor::CopyLine(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn)
{
    while (isspace(mCurrentChar))
    {
        WriteChar(mCurrentChar);
        ReadChar(isrc);
        if (mCurrentChar < 0)
            return false;
    }

    if (mCurrentChar == '#')
    {
        ReadChar(isrc);
        ReadCmdLine(isrc, path, fn);
    }
    else
    {
        if (mCurrentChar == '/')
        {
            ReadChar(isrc);
            if (mCurrentChar == '/')
            {
                SkipCppComment(isrc, path, fn);
                return mCurrentChar >= 0;
            }
            if (mCurrentChar == '*')
            {
                ReadChar(isrc);
                SkipCComment(isrc, path, fn);
                return mCurrentChar >= 0;
            }
            WriteChar('/');
        }

        while (mCurrentChar >= 0)
        {
            WriteChar(mCurrentChar);
            if (mCurrentChar == '\n')
            {
                isrc.LineNumber++;
                ReadChar(isrc);
                break;
            }
            ReadChar(isrc);
        }
    }

    return mCurrentChar >= 0;
}

/**
  \brief Appends the string d to the output.
*/
// 0x83743E70
void cInputPreProcessor::WriteString(const char *d)
{
    while (*d != 0)
        WriteChar(*d++);
}

/**
  \brief Appends c to the output, growing the buffer when it is full (by half, at least by
         kOutputGrowth characters).
*/
// 0x837422D8
void cInputPreProcessor::WriteChar(char c)
{
    if (mOutputTop == mOutputLen)
    {
        int newLen = mOutputLen * 3 / 2;
        if (newLen <= mOutputLen + kOutputGrowth)
            newLen = mOutputLen + kOutputGrowth;

        char *newBuf = new (kMemCategory_System, "cInputPreProcessor buffer", EA::Allocator::MEM_PERM) char[newLen];
        memcpy(newBuf, mOutputBuf, mOutputLen);
        delete[] mOutputBuf;

        mOutputBuf = newBuf;
        mOutputLen = newLen;
    }

    mOutputBuf[mOutputTop++] = c;
}

/**
  \brief Writes the line directive '# <line> "<name>"' for the parser (cInputMapParser::ReadToken).
*/
// 0x83743EC8
void cInputPreProcessor::WriteTagLine(int line, const char *name)
{
    char tag[kPreProcessPathSize + 16];

    sprintf(tag, "# %d \"%s\"\n", line, name);
    WriteString(tag);
}

/**
  \brief Reads the next character of isrc into mCurrentChar (-1 at its end).
*/
// 0x83738B58
void cInputPreProcessor::ReadChar(cInputPreProcessor::tInputSource &isrc)
{
    if (isrc.ReadPtr == isrc.Data + isrc.DataLen)
    {
        mCurrentChar = -1;
    }
    else
    {
        mCurrentChar = static_cast<unsigned char>(*isrc.ReadPtr);
        isrc.ReadPtr++;
    }
}

/**
  \brief Skips a / * comment (after its opening): a comment within one line becomes one space, a
         longer one only its line ends.
*/
// 0x83742378
void cInputPreProcessor::SkipCComment(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn)
{
    bool isOneLine = true;

    for (;;)
    {
        if (mCurrentChar == '\n')
        {
            isrc.LineNumber++;
            WriteChar(mCurrentChar);
            isOneLine = false;
            ReadChar(isrc);
        }
        else if (mCurrentChar == '*')
        {
            ReadChar(isrc);
            if (mCurrentChar == '/')
            {
                ReadChar(isrc);
                if (isOneLine)
                    WriteChar(' ');
                return;
            }
        }
        else if (mCurrentChar < 0)
        {
            Error(isrc, path, fn, "unexpected EOF in comment");
            return;
        }
        else
        {
            ReadChar(isrc);
        }
    }
}

/**
  \brief Skips a // comment (from its second '/'); its line end is kept.
*/
// 0x837424E0
void cInputPreProcessor::SkipCppComment(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn)
{
    for (;;)
    {
        if (mCurrentChar == '\n')
        {
            isrc.LineNumber++;
            WriteChar(mCurrentChar);
            ReadChar(isrc);
            return;
        }

        if (mCurrentChar < 0)
        {
            Error(isrc, path, fn, "unexpected EOF in comment");
            return;
        }
        ReadChar(isrc);
    }
}

/**
  \brief Skips the rest of the line, its end included (the current character is skipped
         without a look, as in the original).
*/
// 0x83738B98
void cInputPreProcessor::SkipToEOL(cInputPreProcessor::tInputSource &isrc)
{
    while (mCurrentChar >= 0)
    {
        ReadChar(isrc);
        if (mCurrentChar == '\n')
        {
            ReadChar(isrc);
            isrc.LineNumber++;
            return;
        }
    }
}

/**
  \brief Runs a preprocessor command (after its '#'): only #include "file" exists, whose file
         (relative to path) is copied in place of the line, followed by a line directive back to
         the including file.
*/
// 0x83744CF0
void cInputPreProcessor::ReadCmdLine(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn)
{
    char buf[16];
    char filename[kPreProcessPathSize];
    char name[kPreProcessPathSize];

    while (isspace(mCurrentChar))
        ReadChar(isrc);

    if (mCurrentChar <= 0)
    {
        Error(isrc, path, fn, "unexpected EOF in pre-processor command");
        return;
    }

    // The command: up to 15 letters.
    char *cmd = buf;
    if (isalpha(mCurrentChar))
    {
        int len = 0;
        do
        {
            len++;
            *cmd++ = mCurrentChar;
            ReadChar(isrc);
        }
        while (len < 15 && isalpha(mCurrentChar));
    }
    *cmd = 0;

    if (strcmp(buf, "include") == 0)
    {
        while (isspace(mCurrentChar))
            ReadChar(isrc);

        if (mCurrentChar != '"')
        {
            Error(isrc, path, fn, "illegal 'include' directive");
            SkipToEOL(isrc);
            return;
        }
        ReadChar(isrc);

        int i = 0;
        while (mCurrentChar != '"')
        {
#line 2122
            XCORE_ASSERT(i < kPreProcessPathSize - 1);

            if (mCurrentChar < 0 || mCurrentChar == '\n')
            {
                Error(isrc, path, fn, "illegal 'include' directive");
                SkipToEOL(isrc);
                return;
            }
            filename[i++] = mCurrentChar;
            ReadChar(isrc);
        }
        filename[i] = 0;
        ReadChar(isrc);

        while (isspace(mCurrentChar))
            ReadChar(isrc);

        if (mCurrentChar >= 0 && mCurrentChar != '\n')
        {
            Error(isrc, path, fn, "illegal 'include' directive");
            SkipToEOL(isrc);
            return;
        }
        if (mCurrentChar == '\n')
            isrc.LineNumber++;

        ReadFile(path, filename);

        sprintf(name, "%s%s", path, fn);
        WriteTagLine(isrc.LineNumber, name);
        ReadChar(isrc);
    }
    else
    {
        Error(isrc, path, fn, "illegal pre-processor directive");
        SkipToEOL(isrc);
    }
}

/**
  \brief Reports a preprocessor error (only an assert: the message is not printed).
  \param err  The message.
*/
// 0x83738C48
void cInputPreProcessor::Error(cInputPreProcessor::tInputSource &isrc, const char *path, const char *fn, const char *err)
{
#line 2166
    XCORE_ASSERT(0);
}

/**
  \brief Starts with kButtonModifierValue as the default button modifier.
*/
// 0x83738C80
cInputExec::cInputExec()
    : mDefaultButtonModifier(kButtonModifierValue)
{
}

/**
  \brief The value of opcode register reg: a temporary, a button with a modifier (from the pad) or
         a configuration value.
*/
// 0x8373CC20
float cInputExec::GetRegister(int reg)
{
#line 2180
    XCORE_ASSERT(reg >= 0 && reg < (1 << 10));

    if (reg < kFirstConfigRegister)
        return mTemp[reg - kFirstTempRegister];

    if (reg >= kFirstButtonRegister && reg < kFirstButtonRegister + kNumInputButtons * kButtonModifierNum)
        return GetButton((reg - kFirstButtonRegister) / kButtonModifierNum, static_cast<eButtonModifiers>((reg - kFirstButtonRegister) % kButtonModifierNum));

    if (reg >= kFirstConfigRegister && reg < kFirstButtonRegister)
        return GetConfig(reg - kFirstConfigRegister);

#line 2195
    XCORE_ASSERT(0);
    return 0.0f;
}

/**
  \brief Temporary register reg.
*/
// 0x83738C90
float &cInputExec::GetTempReg(int reg)
{
#line 2202
    XCORE_ASSERT(reg >= kFirstTempRegister && reg < kFirstTempRegister + kNumTempRegisters);
    return mTemp[reg - kFirstTempRegister];
}

/**
  \brief The pad's button with modifier: its value, or 1/0 for held, pressed, released and
         repeated. kButtonModifierDefault takes mDefaultButtonModifier.
*/
// 0x83738CF8
float cInputExec::GetButton(int button, eButtonModifiers modifier)
{
    switch (modifier)
    {
        case kButtonModifierValue:
            return mPad->GetButtonValue(button);
        case kButtonModifierHeld:
            return mPad->IsButtonHeld(button);
        case kButtonModifierPressed:
            return mPad->IsButtonPressed(button);
        case kButtonModifierReleased:
            return mPad->IsButtonReleased(button);
        case kButtonModifierRepeat:
            return mPad->IsButtonRepeated(button);
        case kButtonModifierDefault:
#line 2226
            XCORE_ASSERT(mDefaultButtonModifier != kButtonModifierDefault);
            return GetButton(button, mDefaultButtonModifier);
    }

#line 2230
    XCORE_ASSERT(0);
    return 0.0f;
}

/**
  \brief Configuration register reg; the pad type (register 0) reads as 0.
*/
// 0x83738E50
float cInputExec::GetConfig(int reg)
{
    if (reg == kConfigPadType)
        return 0.0f;

#line 2243
    XCORE_ASSERT(reg >= 0 && reg < kNumConfigRegisters);
    return mConfig[reg];
}

/**
  \brief Runs program over pad up to its kInputOpCodeEnd.
  \return The value the program leaves in register 0.
*/
// 0x8373CD10
float cInputExec::Execute(cInputPad *pad, tInputOpCode *program)
{
    int pc = 0;
    bool done = false;
    mPad = pad;

    while (!done)
    {
        const tInputOpCode &op = program[pc++];
        switch (op.Base.opcode)
        {
            case kInputOpCodeLoad:
                // The value is the next word of the program.
                GetTempReg(op.Load.dest) = program[pc++].Float.value;
                break;

            case kInputOpCodeMove:
                GetTempReg(op.Unary.dest) = GetRegister(op.Unary.operand);
                break;

            case kInputOpCodeBranchFalse:
                if (GetRegister(op.Branch.operand) == 0.0f)
                    pc += op.Branch.offset;
                break;

            case kInputOpCodeBranch:
                pc += op.Branch.offset;
                break;

            case kInputOpCodeOr:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) != 0.0f || GetRegister(op.Binary.operand2) != 0.0f;
                break;

            case kInputOpCodeAnd:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) != 0.0f && GetRegister(op.Binary.operand2) != 0.0f;
                break;

            case kInputOpCodeGR:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) > GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeGE:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) >= GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeLS:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) < GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeLE:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) <= GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeEQ:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) == GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeNE:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) != GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeAdd:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) + GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeSub:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) - GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeMul:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) * GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeDiv:
                GetTempReg(op.Binary.dest) = GetRegister(op.Binary.operand1) / GetRegister(op.Binary.operand2);
                break;

            case kInputOpCodeMax:
                GetTempReg(op.Binary.dest) = rw::math::vpu::Max(GetRegister(op.Binary.operand1), GetRegister(op.Binary.operand2));
                break;

            case kInputOpCodeMin:
                GetTempReg(op.Binary.dest) = rw::math::vpu::Min(GetRegister(op.Binary.operand1), GetRegister(op.Binary.operand2));
                break;

            case kInputOpCodePow:
                GetTempReg(op.Binary.dest) = rw::math::vpu::Pow(rw::math::vpu::VecFloat(GetRegister(op.Binary.operand1)),
                                                                rw::math::vpu::VecFloat(GetRegister(op.Binary.operand2)));
                break;

            case kInputOpCodeAtan2:
                GetTempReg(op.Binary.dest) = static_cast<float>(atan2(GetRegister(op.Binary.operand1), GetRegister(op.Binary.operand2)));
                break;

            case kInputOpCodeAtan:
                GetTempReg(op.Unary.dest) = rw::math::vpu::ATan(rw::math::vpu::VecFloat(GetRegister(op.Unary.operand)));
                break;

            case kInputOpCodeSin:
                GetTempReg(op.Unary.dest) = rw::math::vpu::Sin(rw::math::vpu::VecFloat(GetRegister(op.Unary.operand)));
                break;

            case kInputOpCodeCos:
                GetTempReg(op.Unary.dest) = rw::math::vpu::Cos(rw::math::vpu::VecFloat(GetRegister(op.Unary.operand)));
                break;

            // The original asserts after exp and log, as when they are folded (ParseUnaryFunc).
            case kInputOpCodeExp:
                GetTempReg(op.Unary.dest) = rw::math::vpu::Exp(rw::math::vpu::VecFloat(GetRegister(op.Unary.operand)));
#line 2354
                XCORE_ASSERT(0);
                break;

            case kInputOpCodeLog:
                GetTempReg(op.Unary.dest) = rw::math::vpu::Log(rw::math::vpu::VecFloat(GetRegister(op.Unary.operand)));
#line 2359
                XCORE_ASSERT(0);
                break;

            case kInputOpCodeFloor:
                GetTempReg(op.Unary.dest) = rw::math::vpu::Floor(rw::math::vpu::VecFloat(GetRegister(op.Unary.operand)));
                break;

            case kInputOpCodeCeil:
                GetTempReg(op.Unary.dest) = rw::math::vpu::Ceil(rw::math::vpu::VecFloat(GetRegister(op.Unary.operand)));
                break;

            case kInputOpCodeAbs:
                GetTempReg(op.Unary.dest) = rw::math::vpu::Abs(GetRegister(op.Unary.operand));
                break;

            case kInputOpCodeSqrt:
                GetTempReg(op.Unary.dest) = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(GetRegister(op.Unary.operand)));
                break;

            case kInputOpCodeMinRadian:
                GetTempReg(op.Unary.dest) = Math::MinRadian(GetRegister(op.Unary.operand));
                break;

            case kInputOpCodeNeg:
                GetTempReg(op.Unary.dest) = -GetRegister(op.Unary.operand);
                break;

            case kInputOpCodeNot:
                GetTempReg(op.Unary.dest) = GetRegister(op.Unary.operand) == 0.0f;
                break;

            case kInputOpCodeEnd:
                done = true;
                break;

            default:
#line 2395
                XCORE_ASSERT(0);
                break;
        }
    }

    return mTemp[0];
}
