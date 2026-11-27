// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL: run-time type info, constructor and destructor of the sound-effect controller base.

#include "sfxctl.hpp"

namespace Sk8 {
namespace Audio {

// An abstract base: type id -1 and no create function.
SndBase::TypeInfo SFXCTL::s_TypeInfo = { -1, "SFXCTL", &SndBase::s_TypeInfo, NULL };

// 0x829055E8
SndBase::TypeInfo *SFXCTL::GetTypeInfo() const
{
    return &SFXCTL::s_TypeInfo;
}

// 0x829055F8
const char *SFXCTL::GetTypeName() const
{
    return SFXCTL::s_TypeInfo.typeName;
}

// 0x82905610
SFXCTL::SFXCTL()
{
}

// 0x82905660
SFXCTL::~SFXCTL()
{
}

} // namespace Audio
} // namespace Sk8
