// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc string tokenizer: finds the delimiter-separated tokens of an 8-bit string.
///
/// The functions sit on the lines of the original source (PDB line table).

#include "rw/core/stdc/string.h"
#include <stddef.h>
namespace rw {
namespace core {
namespace stdc {

/**
  \brief Tells whether a character is one of a set of delimiters.
  \param ch     The character.
  \param delim  The delimiters (a 0-terminated string).
  \return       true when ch is in delim (never for the terminator 0).
  The whole delimiter string is scanned, also after a match.
*/
// 0x833EF728
static bool IsCharacterADelimitor(char ch, const char *delim)
{
    bool result = false;

    while (*delim != 0)
    {
        if (ch == *delim)
        {
            result = true;
        }
        delim++;
    }
    return result;
}










/**
  \brief Finds the first token of a string.
  \param source             The string.
  \param delimitors         The characters that separate tokens (a 0-terminated string).
  \param tokenStringLength  Receives the token's length in characters (0 when there is none).
  \return                   The token's first character in source, or NULL when the string holds
                            only delimiters.
  Leading delimiters are skipped; the token ends at the next delimiter or the end of the string.
*/
// 0x833EF768
const char *GetFirstTokenInString(const char *source, const char *delimitors, unsigned int *tokenStringLength)
{
    unsigned int tokenLength;

    while (IsCharacterADelimitor(*source, delimitors))
    {
        source++;
    }

    const char *tokenStart = source;
    while (*source != 0 && !IsCharacterADelimitor(*source, delimitors))
    {
        source++;
    }
    const char *token;
    if (tokenStart == source)
    {
        // Only delimiters (or nothing) left: no token.
        tokenLength = 0; token = NULL;
    }
    else { tokenLength = static_cast<unsigned int>(source - tokenStart); token = tokenStart; }
    *tokenStringLength = tokenLength;
    return token;
}












/**
  \brief Finds the token after the current one.
  \param currentTokenPointer  The current token (a pointer into the string, as returned by
                              GetFirstTokenInString or GetNextTokenInString).
  \param delimitors           The characters that separate tokens (a 0-terminated string).
  \param tokenStringLength    Receives the token's length in characters (0 when there is none).
  \return                     The next token's first character, or NULL when no token follows.
*/
// 0x833EF850
const char *GetNextTokenInString(const char *currentTokenPointer, const char *delimitors, unsigned int *tokenStringLength)
{
    // Skip the rest of the current token, then find the next token as GetFirstTokenInString does.
    while (*currentTokenPointer != 0 && !IsCharacterADelimitor(*currentTokenPointer, delimitors))
    {
        currentTokenPointer++;
    }
    unsigned int tokenLength;
    while (IsCharacterADelimitor(*currentTokenPointer, delimitors))
    {
        currentTokenPointer++;
    }

    const char *tokenStart = currentTokenPointer;
    while (*currentTokenPointer != 0 && !IsCharacterADelimitor(*currentTokenPointer, delimitors))
    {
        currentTokenPointer++;
    }
    const char *token;
    if (tokenStart == currentTokenPointer)
    {
        // Only delimiters (or nothing) left: no token.
        tokenLength = 0; token = NULL;
    }
    else { tokenLength = static_cast<unsigned int>(currentTokenPointer - tokenStart); token = tokenStart; }
    *tokenStringLength = tokenLength;
    return token;
}

} // namespace stdc
} // namespace core
} // namespace rw
