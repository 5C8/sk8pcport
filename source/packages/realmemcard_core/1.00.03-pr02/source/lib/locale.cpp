// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::Locale: the library's localized strings. GetString fetches a string through the callback the
/// game sets and formats its parameters into one of a ring of static buffers.
/// The library shipped without debug info: rebuilt from the binary (asserts on the binary's lines; names of
/// the statics and of GetString's locals from the Skate 2 PDB, realmemcard_core 1.01.00).

#include "realmemcard_core/locale.h"
#include "eaassert/eaassert.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/// Most parameters one localized string can format (the parameter type string's length).
#define MAX_LOCALE_PARAMETERS 8

/// Number of buffers GetString formats into, in turn (a result stays valid for this many calls).
#define LOCALE_NUM_MSG_BUFFERS 5

/// Length in characters of each GetString buffer.
#define LOCALE_MSG_BUFFER_LENGTH 1024

namespace RealmcCore {
namespace Locale {
static wchar_t gTrcMsgBuffer[LOCALE_NUM_MSG_BUFFERS][LOCALE_MSG_BUFFER_LENGTH];
static int gTrcMsgBufferIndex = 0;
static const char *(*gLocaleCallback)(int) = NULL;

/** \brief Set the callback that returns the localized string of an id (the game's string table). */
// 0x83A4E640
void SetLocaleGetStrCallback(const char *(*cb)(int))
{
    gLocaleCallback = cb;
}

/**
  \brief Fetch a localized string and substitute its parameters.
  \param strID           Id of the string.
  \param parameterTypes  One character per parameter that follows ('c' char, 'd' int, 's' wide string, 'p'
                         pointer), or NULL for none.
  \return                The formatted string, in a static buffer that the fifth next call reuses.
*/
// 0x83A4E650
const wchar_t *GetString(int strID, const char *parameterTypes, ...)
{


    // Every parameter is kept as an int (a string as its pointer).
    const int numParameters = (parameterTypes != NULL) ? (int)strlen(parameterTypes) : 0;
    EA_ASSERT_MSG(numParameters <= MAX_LOCALE_PARAMETERS, "Error in RealmcCore::Locale::GetString: too many parameters!\n");



    int param[MAX_LOCALE_PARAMETERS];
    va_list args;



    va_start(args, parameterTypes);

    for (int i = 0; i < numParameters; ++i)
    {




        switch (parameterTypes[i])
        {
        case 'c':
            // The char was promoted to int by the call: va_arg(args, char) is undefined (C++ [cstdarg]).
            param[i] = (char)va_arg(args, int);
            break;

        case 'd':
        case 'p':
        case 's':
            param[i] = va_arg(args, int);
            break;





        default:
            EA_FAIL_MSG("Error in RealmcCore::Locale::GetString: unsupported parameter type!");
            break;
        }
    }
    va_end(args);





    // The game's string table returns wide text through a narrow pointer.
    EA_ASSERT_MSG(gLocaleCallback, "Error in RealmcCore::Locale::GetString: No locale callback found!\n");

    const char *pStr = gLocaleCallback(strID);


    if (pStr == NULL)
    {

        char msg[256];
        sprintf(msg, "Error in RealmcCore::Locale::GetString: string (id=%d) not found in the locale file\n", strID);

        EA_ASSERT_MSG(pStr, msg);
    }











    // Copy the string into the next buffer of the ring: "%n" (n = 1..9) is replaced by parameter n,
    // double quotes are dropped. The terminating zero is copied too, inside the loop.
    const int bufferIndex = gTrcMsgBufferIndex;
    wchar_t *dst = gTrcMsgBuffer[bufferIndex];
    bool parameterNext = false;
    const short *src = (const short *)pStr;




    do
    {
        if (parameterNext)
        {
            const int index = *src - '1';
            switch (parameterTypes[index])
            {
            case 's':
            {
                const wchar_t *str = (const wchar_t *)param[index];
                while (*str != 0)
                    *dst++ = *str++;
                break;
            }




            case 'd':
            {
                int value = param[index];
                if (value < 0)
                {
                    *dst++ = L'-';
                    value = -value;
                }

                // Count the digits, then write them backwards from the end of numstr.
                int numDigits = 0;
                int rest = value;
                do
                {
                    ++numDigits;
                    rest /= 10;
                } while (rest != 0);

                char numstr[20];
                char *digit = &numstr[numDigits];
                *digit = '\0';
                do
                {
                    --digit;
                    --numDigits;
                    *digit = (char)('0' + value % 10);
                    value /= 10;
                } while (numDigits != 0);

                for (char *val = numstr; *val != '\0'; ++val)
                    *dst++ = *val;
                break;
            }









            default:
            {
                char msg[256];
                sprintf(msg, "Error in RealmcCore::Locale::GetString: Unhandled type: %c\n", parameterTypes[index]);

                EA_FAIL_MSG(msg);
                break;
            }
            }


            parameterNext = false;
        }
        else if (*src == '%')
        {
            parameterNext = true;
        }
        else if (*src != '"')
        {
            *dst++ = *src;
        }
    } while (*src++ != 0);

    *dst = 0;
    gTrcMsgBufferIndex = (gTrcMsgBufferIndex + 1) % LOCALE_NUM_MSG_BUFFERS;
    return gTrcMsgBuffer[bufferIndex];
}







/**
  \brief Widen an ASCII string; "\xhhhh" (up to four lower-case hex digits) gives that character code.
  \param src  The ASCII string.
  \param dst  Receives the wide string, zero-terminated.
*/
// 0x83A4EAD8
void ConvertAsciiToUnicode(const char *src, unsigned short *dst)
{
    EA_ASSERT_MSG(dst != NULL, "Error in RealmcCore::Locale::ConvertAsciiToUnicode: invalid destination buffer pointer!\n");
    EA_ASSERT_MSG(src != NULL, "Error in RealmcCore::Locale::ConvertAsciiToUnicode: invalid source buffer pointer!\n");

    while (*src != '\0')
    {
        bool isHex = false;
        int value = 0;
        if (src[0] == '\\' && src[1] == 'x')
        {
            // A "\x" escape: a digit that is not hex makes it plain text; the end of the string ends it.
            isHex = true;
            int i = 0;
            do
            {
                const char c = src[2 + i];
                if (c == '\0')
                    break;
                int digit;
                if (c >= '0' && c <= '9')
                {
                    digit = (unsigned char)c - '0';
                }
                else if (c >= 'a' && c <= 'f')
                {
                    digit = (unsigned char)c - 'a' + 10;
                }
                else
                {
                    isHex = false;
                    break;
                }
                value = value * 16 + digit;
                ++i;
            } while (i < 4);
        }

        // An escape always consumes six characters.
        if (isHex)
        {
            *dst = (unsigned short)value;
            src += 6;
        }
        else
        {
            *dst = (unsigned char)*src;
            src += 1;
        }
        ++dst;
    }
    *dst = 0;
}

/** \brief Length of a wide string in characters (0 for NULL). */
// 0x83A4EC68
int GetWstrLength(const wchar_t *str)
{
    int length = 0;
    if (str != NULL)
    {
        while (*str != 0)
        {
            ++str;
            ++length;
        }
    }
    return length;
}

} // namespace Locale
} // namespace RealmcCore
