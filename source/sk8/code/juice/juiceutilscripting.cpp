// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "Utility" Juice script commands: messages to the TTY or to a file, and TTY channel switches.

#include "juiceutilscripting.h"

#include "rw/core/stdc/string.h"
#include "scaffold/util/fixfilepath.h"
#include "xcore/impl/print.h"

#include <stdio.h>

namespace Juice {
namespace Scripting {

/// Registers the commands with the Juice server.
// 0x82A9F5B8
JuiceUtilScripting::JuiceUtilScripting()
{
    AutoRegister();
}

// 0x82A94B68
JuiceUtilScripting::~JuiceUtilScripting()
{
}

/// Registers each command under its name, with the help text the server shows for it.
// 0x82A9B730
void JuiceUtilScripting::AutoRegister() const
{
    Register(this, &JuiceUtilScripting::WriteToTTY, "WriteToTTY", "string stringTTY; writtenBtyes (outputs TTY message up to 1000 characters)");
    Register(this, &JuiceUtilScripting::WriteToFile, "WriteToFile", "string filename, string text, int value, int overwrite, [optional] int newline; writtenBytes (returns the number of bytes written, capped at a 1000 characters)");
    Register(this, &JuiceUtilScripting::EnableAllTTYChannels, "EnableAllTTYChannels", "None; boolSuccess (Enables all tty channels which are off by default)");
    Register(this, &JuiceUtilScripting::DisableAllTTYChannels, "DisableAllTTYChannels", "None; boolSuccess (Disables all tty channels which are off by default)");
    Register(this, &JuiceUtilScripting::EnableJuiceTTYChannel, "EnableJuiceTTYChannel", "None; boolSuccess (Enables the Juice TTY Channel)");
    Register(this, &JuiceUtilScripting::DisableJuiceTTYChannel, "DisableJuiceTTYChannel", "None; boolSuccess (Disables the Juice TTY Channel)");
    Register(this, &JuiceUtilScripting::DisableAnimTTYChannel, "DisableAnimTTYChannel", "None; boolSuccess (Disables the (annoying) Anim TTY Channel)");
}

// 0x82A94B80
const char *JuiceUtilScripting::GetNamespaceName() const
{
    return "Utility";
}

/**
  \brief Prints a message on the Juice TTY channel.
  \param args  The message (up to 1000 characters).
  \return      The length of the message.
*/
// 0x82A94B90
const int JuiceUtilScripting::WriteToTTY(VarArgs &args)
#line 61
{
    char msg[1000];
    args.GetString(msg, sizeof(msg));
    // The Juice channel is off by default: it is switched on for this message only.
    xcore::GetPrintManager()->EnableChannel("Juice");
    XCORE_PRINT("Juice", "%s%s\n", "Juice RPC: ", msg);
    xcore::GetPrintManager()->DisableChannel("Juice");

    return rw::core::stdc::StringLength(msg);
}

/**
  \brief Enables every TTY channel that is off by default.
  \param args  No arguments.
  \return      1.
*/
// 0x82A94C58
const int JuiceUtilScripting::EnableAllTTYChannels(VarArgs &args)
{
    xcore::GetPrintManager()->EnableChannel("Default");
    xcore::GetPrintManager()->EnableChannel("AiPath");
    xcore::GetPrintManager()->EnableChannel("Anim");
    xcore::GetPrintManager()->EnableChannel("Audio");
    xcore::GetPrintManager()->EnableChannel("Camera");
    xcore::GetPrintManager()->EnableChannel("Challenge");
    xcore::GetPrintManager()->EnableChannel("Compression");
    xcore::GetPrintManager()->EnableChannel("DataSys");
    xcore::GetPrintManager()->EnableChannel("Lua");
    xcore::GetPrintManager()->EnableChannel("Juice");
    xcore::GetPrintManager()->EnableChannel("Physics");
    xcore::GetPrintManager()->EnableChannel("Plasma");
    xcore::GetPrintManager()->EnableChannel("Render");
    xcore::GetPrintManager()->EnableChannel("State");
    xcore::GetPrintManager()->EnableChannel("Tests");
    xcore::GetPrintManager()->EnableChannel("APT");
    xcore::GetPrintManager()->EnableChannel("FE");
    xcore::GetPrintManager()->EnableChannel("LivingWorld");
    xcore::GetPrintManager()->EnableChannel("Scoring");
    xcore::GetPrintManager()->EnableChannel("ROPA2");
    return 1;
}

/**
  \brief Disables every TTY channel that is off by default.
  \param args  No arguments.
  \return      1.
*/
// 0x82A94EF0
const int JuiceUtilScripting::DisableAllTTYChannels(VarArgs &args)
{
    xcore::GetPrintManager()->DisableChannel("Default");
    xcore::GetPrintManager()->DisableChannel("AiPath");
    xcore::GetPrintManager()->DisableChannel("Anim");
    xcore::GetPrintManager()->DisableChannel("Audio");
    xcore::GetPrintManager()->DisableChannel("Camera");
    xcore::GetPrintManager()->DisableChannel("Challenge");
    xcore::GetPrintManager()->DisableChannel("Compression");
    xcore::GetPrintManager()->DisableChannel("DataSys");
    xcore::GetPrintManager()->DisableChannel("Lua");
    xcore::GetPrintManager()->DisableChannel("Juice");
    xcore::GetPrintManager()->DisableChannel("Physics");
    xcore::GetPrintManager()->DisableChannel("Plasma");
    xcore::GetPrintManager()->DisableChannel("Render");
    xcore::GetPrintManager()->DisableChannel("State");
    xcore::GetPrintManager()->DisableChannel("Tests");
    xcore::GetPrintManager()->DisableChannel("APT");
    xcore::GetPrintManager()->DisableChannel("FE");
    xcore::GetPrintManager()->DisableChannel("LivingWorld");
    xcore::GetPrintManager()->DisableChannel("Scoring");
    xcore::GetPrintManager()->DisableChannel("ROPA2");
    return 1;
}

// 0x82A95188
const int JuiceUtilScripting::EnableJuiceTTYChannel(VarArgs &args)
{
    xcore::GetPrintManager()->EnableChannel("Juice");
    return 1;
}

// 0x82A951D8
const int JuiceUtilScripting::DisableJuiceTTYChannel(VarArgs &args)
{
    xcore::GetPrintManager()->DisableChannel("Juice");
    return 1;
}

/**
  \brief Meant to disable the Anim TTY channel.
  \param args  No arguments.
  \return      1.
*/
// 0x82A95228
const int JuiceUtilScripting::DisableAnimTTYChannel(VarArgs &args)
{
    // As shipped, this enables the channel (the binary calls EnableChannel).
    xcore::GetPrintManager()->EnableChannel("Anim");
    return 1;
}

/**
  \brief Writes a text to a file.
  \param args  The file name and the text (up to 1000 characters), then optionally a number to
               append to the text, a flag that appends to the file instead of overwriting it, and
               a flag that ends the text with a line break when it is 1.
  \return      1 when the file was written, 0 otherwise.
*/
// 0x82A95278
const int JuiceUtilScripting::WriteToFile(VarArgs &args)
{
    const int numArgs = args.GetNumberOfRemainingArgs();
    int result = 0;

    if (numArgs >= 2)
    {
        char filename[256];
        char msg[1000];
        args.GetString(filename, sizeof(filename));
        args.GetString(msg, sizeof(msg));

        if (rw::core::stdc::StringLength(filename) != 0)
        {
            if (numArgs >= 3)
            {
                int intvalue = 0;
                char intbuf[256];
                args.GetInt(intvalue);
                rw::core::stdc::StringCat(msg, rw::core::stdc::ConvertIToA(intvalue, intbuf, 10));
            }

            int flags = 0;
            if (numArgs >= 4)
                args.GetInt(flags);

            if (numArgs >= 5)
            {
                int newLine = 0;
                args.GetInt(newLine);
                if (newLine == 1)
                    rw::core::stdc::StringnCat(msg, "\r\n", 2);
            }

            const unsigned int length = rw::core::stdc::StringLength(msg);
            char file_name[256];
            FixFopenPath(filename, file_name);

            // The "overwrite" argument of the help text appends to the file when it is not 0.
            FILE *file;
            if (flags == 0)
                file = fopen(file_name, "wt");
            else
                file = fopen(file_name, "at");
            if (file == NULL)
                return 0;

            fwrite(msg, 1, length, file);
            fclose(file);
            result = 1;
        }
    }

    return result;
}

} // namespace Scripting
} // namespace Juice
