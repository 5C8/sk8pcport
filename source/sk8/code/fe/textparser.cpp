// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::cTextParser: reads tokens, numbers and quoted strings from a text buffer.

#include "textparser.h"

#include "xcore/impl/assert.h"

#include <ctype.h>
#include <stdlib.h>

namespace Sk8 {

// 0x83809908
#line 9
cTextParser::cTextParser()
{
    buf = NULL;
    bufLen = 0;
    bufIndex = 0;
}

// 0x83809938
/**
  \brief Starts parsing a buffer (reads its first character).
  \param inBuf  The text.
  \param len    Its length.
*/
#line 19
void cTextParser::Init(const char *inBuf, int len)
{
    buf = inBuf;
    bufLen = len;
    bufIndex = 0;

    isEOF = false;
    curLineNum = 0;

    readByte();
}

// 0x838099A8
/**
  \brief Reads the next token as an integer.
*/
#line 34
int cTextParser::GetInteger()
{
    SkipSpace();

    const char *token = GetToken();
    return atoi(token);
}

// 0x838099E8
/**
  \brief Reads the next token as a float.
*/
#line 45
float cTextParser::GetFloat()
{
    SkipSpace();

    const char *token = GetToken();
    return static_cast<float>(atof(token));
}

// 0x83809A28
/**
  \brief Reads the next token: characters up to white space, a comma or a parenthesis.
  \return  The token (in curToken).
*/
#line 56
const char *cTextParser::GetToken()
{
    SkipSpace();

    char *tokPtr = curToken;





    while (curChar != 0 && !isspace(curChar) && curChar != '\n' && curChar != ',' && curChar != '(' && curChar != ')')
    {
        XCORE_ASSERT(tokPtr - curToken < arraysize(curToken));

        *tokPtr++ = curChar;
        readByte();
    }

    *tokPtr = 0;
    return curToken;
}

// 0x83809B38
/**
  \brief Reads a quoted string (without its quotes).
  \return  The string (in curToken).
*/
#line 81
const char *cTextParser::GetTokenStripQuotes()
{
    SkipSpace();
    SkipToken("\"");

    char *tokPtr = curToken;

    while (curChar != 0 && curChar != '"')
    {
        XCORE_ASSERT(tokPtr - curToken < arraysize(curToken));

        *tokPtr++ = curChar;
        readByte();
    }

    XCORE_ASSERT(curChar == '\"');
    *tokPtr = 0;
    readByte();

    return curToken;
}

// 0x83809C40
/**
  \brief Skips an expected text (case-insensitive; asserts that it is there).
  \param s  The text.
*/
#line 106
void cTextParser::SkipToken(const char *s)
{
    SkipSpace();
    while (*s != 0)
    {
        XCORE_ASSERT(tolower(*s) == tolower(curChar));

        s++;
        readByte();
    }
}

// 0x83809CE8
/**
  \brief Skips white space.
*/
#line 121
void cTextParser::SkipSpace()
{
    while (isspace(curChar))
        readByte();
}

// 0x83809D30
/**
  \brief Skips the rest of the line, its line feed included.
*/
#line 130
void cTextParser::SkipLine()
{
    while (curChar != 0 && curChar != '\n')
        readByte();

    readByte();
}

} // namespace Sk8
