// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::cTextParser: a simple tokenizer over a text buffer.

#ifndef FE_TEXTPARSER_H
#define FE_TEXTPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

/// Reads a text buffer one character at a time (carriage returns skipped, lines counted): tokens (up to white
/// space, a comma or a parenthesis), quoted strings, integers and floats.
class cTextParser
{
    int bufLen;
    int bufIndex;
    const char *buf;
    bool isEOF;
    char curChar;
    int curLineNum;
    char curToken[256];

public:
    cTextParser();

    void Init(const char *inBuf, int len);

    void SkipSpace();

    void SkipToken(const char *s);

    void SkipLine();

    const char *GetToken();

    const char *GetTokenStripQuotes();

    int GetInteger();

    float GetFloat();

    bool IsEOF() const
    {
        return isEOF;
    }

private:
    char readByte()
    {
        if (bufIndex >= bufLen)
        {
            isEOF = true;
            curChar = 0;
        }
        else
        {
            curChar = buf[bufIndex++];
            if (curChar == 13)
                readByte();
            if (curChar == 10)
                ++curLineNum;
        }

        return curChar;
    }
};

} // namespace Sk8

#endif // FE_TEXTPARSER_H
