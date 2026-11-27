// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Saving and loading the console variables to and from an ini file.

#ifndef SCAFFOLD_CORE_CONFMAN_CONSOLEVARSERIALIZER_H
#define SCAFFOLD_CORE_CONFMAN_CONSOLEVARSERIALIZER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inifile.h"

class cVarSection;
struct tVarLabel;

/// Writes the console variable sections and labels to an ini file (Serialize) and sets them from one
/// (Deserialize), through a cIniFile.
class cVarSerializer
{
    cIniFile mIniFile;

public:
    cVarSerializer();

    virtual ~cVarSerializer();

    void Serialize(const char *filename);

    void Deserialize(const char *filename);

private:
    void WriteSection(cVarSection *section);

    void WriteLabel(const char *section, tVarLabel *label);

    void ReadSection(cVarSection *section);

    void ReadLabel(const char *section, tVarLabel *label);
};

/// Console command callbacks: save the console variables to / load them from console.ini.
void SerializeFn(void *dummy);

void DeserializeFn(void *dummy);

#endif // SCAFFOLD_CORE_CONFMAN_CONSOLEVARSERIALIZER_H
