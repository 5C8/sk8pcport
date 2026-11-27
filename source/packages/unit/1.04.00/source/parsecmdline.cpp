// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::Parse_CommandLine: splits the title's command line into the unit test runner's arguments.
///
/// The unit library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters from the Skate 2 PDB; the layout is a reconstruction).

#include <xtl.h>
#include <string.h>
#include "parsecmdline.h"

namespace EATest {

/**
  \brief Fills an empty argument list from the title's command line (words separated by spaces),
         copying each word into the caller's buffers.
  \param argCount  The argument count; nothing is parsed unless it is 0 or less. Set to the number
                   of words.
  \param argList   The argument buffers (each large enough for one word).
*/
// 0x831BA740
void Parse_CommandLine(int &argCount, char **argList)
{
    if (argCount <= 0)
    {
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
    }
}

} // namespace EATest
