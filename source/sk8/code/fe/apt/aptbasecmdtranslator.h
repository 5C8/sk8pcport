// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AptBaseCmdTranslator: base class of the front end's Apt command translators.

#ifndef FE_APT_APTBASECMDTRANSLATOR_H
#define FE_APT_APTBASECMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aptextobject.h"
#include "EASTL/string.h"
#include "fe/fe_thumbnail.h"    // AptValueType

class AptValue;

namespace Sk8 {
namespace FE {

/// Size of a translator name buffer, terminating zero included (the constructor asserts
/// strlen( translatorName ) < kMaxTranslatorName).
enum { kMaxTranslatorName = 32 };

/// Base of the command translators (61 subclasses in fe/fecmdtrans): Apt extension objects
/// whose methods the front end's ActionScript calls, named and hashed by translator name. The
/// static helpers read the parameters of the current Apt call (type-checked by assert) and add
/// named fields to the object returned to ActionScript.
class AptBaseCmdTranslator : public AptExtObject
{
    char mTranslatorName[kMaxTranslatorName];
    unsigned int mTranslatorHash;
    static eastl::basic_string<char,eastl::allocator> mString;

public:
    AptBaseCmdTranslator(const char *translatorName);

    virtual ~AptBaseCmdTranslator();

    // 0x83831028
    virtual const char *GetName()
    {
        return mTranslatorName;
    }

    // 0x83831038
    virtual unsigned int GetTranslatorHash()
    {
        return mTranslatorHash;
    }

protected:
    static int GetIntParam(int paramIndex);

    static const eastl::basic_string<char,eastl::allocator> &GetStringParam(int paramIndex);

    static float GetFloatParam(int paramIndex);

    static bool GetBoolParam(int paramIndex);

    static AptValueType GetParamType(int paramIndex);

    static void AddReturnParam(AptValue *pReturn, const char *field, float value);

    static void AddReturnParam(AptValue *pReturn, const char *field, bool value);

    static void AddReturnParam(AptValue *pReturn, const char *field, int value);

    static void AddReturnParam(AptValue *pReturn, const char *field, const eastl::basic_string<char,eastl::allocator> *value);

    static void AddReturnParam(AptValue *pReturn, const char *field, const char *value);
};

} // namespace FE
} // namespace Sk8

/// Used in a translator's Initialize: creates the native function for the static sMethod_<name>, keeps it in
/// psMethod_<name> and registers it on the translator as <name>. One source line per method, as the binary's line
/// tables show (game170: MessengerCmdTranslator::Initialize, ten methods on ten lines). The macro's name is a
/// reconstruction.
#define APT_REGISTER_METHOD(name) \
    psMethod_##name = CreateNewAptFunction((void *)sMethod_##name); SetFunction(#name, psMethod_##name)

#endif // FE_APT_APTBASECMDTRANSLATOR_H
