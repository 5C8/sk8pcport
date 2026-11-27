// (c) Electronic Arts. All Rights Reserved.

/// \file
/// String functions: formatted printing into a static or a caller's buffer and a case-insensitive
/// substring search.

/*************************************************************************************************************
 Includes
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "rw/core/debug/debug.h"
#include "rw/core/string.h"

/*************************************************************************************************************
 Defines
 */

/**
Used by rwGenericSprintf function to control length of output string buffer.
*/
#define rw_MAXGENERICSPRINTFSTRINGLEN 1024

/// The safe vsnprintf: always null terminates the buffer.
#define RwVsnprintf rwSafeVsnprintf

/*************************************************************************************************************
 Functions
 */

/**
  \brief Inline version of printf: formats an argument list into a string.
  \param format  The 'printf' style format string / text.
  \param ...     The variable argument list for the parameters of the printf string.
  \return        A string holding the formatted text. Do NOT delete this string. Its maximum length
                 is rw_MAXGENERICSPRINTFSTRINGLEN, and it is overwritten by the next call.
*/
// 0x833CFAD8
#line 68
char *
rwGenericSprintf(const char *format, ...)
{
    va_list ap;
    char *pString;

    /* No debug macros here */

    va_start(ap, format);
    pString = rwGenericSprintfVL(format, ap);
    va_end(ap);

    return pString;
}

/**
  \brief Formats a va_list into a string, for functions whose input is a variable argument list (...)
         such as rwGenericSprintf.
  \param format  The 'printf' style format string / text.
  \param args    The variable argument list for the parameters of the printf string (va_start
                 already applied).
  \return        A string holding the formatted text. Do NOT delete this string. Its maximum length
                 is rw_MAXGENERICSPRINTFSTRINGLEN, and it is overwritten by the next call.
*/
// 0x833C9ED8
#line 93
char *
rwGenericSprintfVL(const char *format, va_list args)
{
    static char outputMsg[rw_MAXGENERICSPRINTFSTRINGLEN];

    RwVsnprintf(outputMsg, rw_MAXGENERICSPRINTFSTRINGLEN, format, args);

    return outputMsg;
}

/**
  \brief Converts a character to its upper case equivalent.
  \param character  The character to be converted.
  \return           The upper case conversion of the supplied character.
*/
// 0x833BB278
#line 167
static char
upperchar(char character)
{
    if (character >= 'a' && character <= 'z')
    {
        character -= 'a' - 'A';
    }

    return character;
}

/**
  \brief Determines if a string exists within another string, with a case insensitive comparison.
  \param string1  The string to be searched.
  \param string2  The string to search for.
  \return         Pointer to the string to search for within the source string, or NULL if not found.
*/
// 0x833BB298
#line 189
char *
RwStristr(char *string1, const char *string2)
{
    unsigned int i;
    unsigned int j;
    unsigned int string2Length;
    unsigned int inLength;
    char first;

    string2Length = strlen(string2);
    inLength = strlen(string1) - string2Length;
    first = upperchar(string2[0]);

    // The start positions tried are 0 to inLength - 1: a match that ends at the last character of
    // string1 is not found (as shipped).
    for (i = 0; i < inLength; i++)
    {
        if (upperchar(string1[i]) == first)
        {
            for (j = 1; j < string2Length; j++)
            {
                if (upperchar(string1[i + j]) != upperchar(string2[j]))
                {
                    break;
                }
            }

            if (j == string2Length)
            {
                return &string1[i];
            }
        }
    }

    return NULL;
}

/**
  \brief A safe version of vsnprintf(). vsnprintf() does not null terminate its target string if it
         runs out of space; this version guarantees that the target string is null terminated.
  \param buffer  Target buffer for output.
  \param count   Maximum number of characters to write.
  \param format  Format specification.
  \param args    Pointer to list of arguments.
  \return        The same as vsnprintf: the number of characters written to the given buffer. If the
                 string needs more than count characters, count characters are stored in buffer and
                 a negative value is returned. The buffer is null terminated either way.
*/
// 0x833C0910
#line 243
int
rwSafeVsnprintf(char *buffer, unsigned int count, const char *format, va_list args)
{
    int charactersWritten;

    // count includes the terminator, so it must not be 0.
    rwASSERT(count);

    /* vsnprintf does not put a NULL terminator at the end of the string if there is not
     * enough room in the given buffer. So ensure that there is always a NULL terminator */
    charactersWritten = vsnprintf(buffer, count, format, args);

    /* make sure that it is NULL terminated */
    buffer[count-1] = (char)0;

    return charactersWritten;
}

/**
  \brief An snprintf() wrapper on rwSafeVsnprintf.
  \param buffer  Target buffer for output.
  \param count   Maximum number of characters to write.
  \param format  Format specification.
  \param ...     The arguments of the format string.
  \return        The same as rwSafeVsnprintf.
*/
// 0x833C09B8
#line 309
int
RwSnprintf(char *buffer, unsigned int count, const char *format, ...)
{
    va_list args;
    int numCharacters;

    va_start(args, format);
    numCharacters = RwVsnprintf(buffer, count, format, args);
    va_end(args);

    return numCharacters;
}
