// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xenon host functions of the trap2 test API: byte order conversion to the server's big-endian
/// format, the default ITestAPIOverrider hooks and the command line parser.
///
/// The trap2 library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters and locals from the Skate 2 PDB; the layout is a reconstruction).

#include <xtl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "testapi/testapi.h"
#include "../testapiparsecmdline.h"

namespace Trap {

/**
  \brief Converts a value to the server's byte order (big-endian), reversing its bytes.
  \param src  The value.
  \return     The value with its bytes reversed.
*/
// 0x831BA7F8
int Endian(int src)
{
    return ((src & 0xFF) << 24) | ((src & 0xFF00) << 8) | ((src >> 8) & 0xFF00) | ((src >> 24) & 0xFF);
}

/**
  \brief Stores a value at dest in the server's byte order.
  \param dest  Where to store it.
  \param src   The value.
*/
// 0x831BA818
void EndianIntCopy(char *dest, int src)
{
    *(int *)dest = Endian(src);
}

/**
  \brief Stores a double at dest in the server's byte order (all eight bytes reversed).
  \param dest  Where to store it.
  \param src   The value.
*/
// 0x831BA838
void EndianDoubleCopy(char *dest, double src)
{
    union
    {
        double d;
        __int64 i;
    } tmp;

    tmp.d = src;
    tmp.i = (tmp.i << 56)
          | ((tmp.i << 40) & 0x00FF000000000000LL)
          | ((tmp.i << 24) & 0x0000FF0000000000LL)
          | ((tmp.i << 8) & 0x000000FF00000000LL)
          | ((tmp.i >> 8) & 0x00000000FF000000LL)
          | ((tmp.i >> 24) & 0x0000000000FF0000LL)
          | ((tmp.i >> 40) & 0x000000000000FF00LL)
          | ((tmp.i >> 56) & 0x00000000000000FFLL);
    *(__int64 *)dest = tmp.i;
}

/**
  \brief Default allocation hook: global operator new (the name is ignored).
  \param size  Bytes to allocate.
  \return      The memory.
*/
// 0x831BA8A8
void *TestAPI::ITestAPIOverrider::Alloc(unsigned int size, const char *)
{
    return ::operator new(size);
}

/**
  \brief Default free hook: global operator delete.
  \param ptr  The memory.
*/
// 0x831BA8B0
void TestAPI::ITestAPIOverrider::Free(void *ptr)
{
    ::operator delete(ptr);
}

/**
  \brief Default print hook: formats the text and writes it to the debugger output.
  \param format  printf format.
*/
// 0x831BA8B8
void TestAPI::ITestAPIOverrider::Print(const char *format, ...)
{
    char tempstr[8192];
    va_list arglist;

    va_start(arglist, format);
    vsprintf(tempstr, format, arglist);
    va_end(arglist);

    OutputDebugStringA(tempstr);
}

/**
  \brief Default assert hook: prints the message and exits when the condition fails.
  \param condition   The asserted condition.
  \param expression  The message (printed as the format string).
*/
// 0x831BA918
void TestAPI::ITestAPIOverrider::Assert(bool condition, const char *expression)
{
    if (!condition)
    {
        Print(expression);
        exit(0);
    }
}

/**
  \brief Fills an empty argument list from the title's command line (words separated by spaces),
         copying each word into the caller's buffers.
  \param argCount  The argument count; nothing is parsed unless it is 0 or less. Set to the number
                   of words.
  \param argList   The argument buffers (each large enough for one word).
  \return          The number of words, or 0 if the list was not empty.
*/
// 0x831BA960
int Parse_CommandLine(int &argCount, char **argList)
{
    if (argCount > 0)
    {
        return 0;
    }

    int count = 0;
    char *commandLine = GetCommandLineA();
    const char *token = strtok(commandLine, " ");
    strcpy(argList[0], token);

    while ((token = strtok(NULL, " ")) != NULL)
    {
        ++count;
        strcpy(argList[count], token);
    }

    argCount = count + 1;
    return count + 1;
}

} // namespace Trap
