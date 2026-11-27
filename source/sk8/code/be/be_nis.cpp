// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BE::NISBackEnd: the pros' biographies (name, hometown, stance, character profile).
#include "be_nis.h"
namespace Sk8 {
namespace BE {
// 0x83870DC0
/// Fills the biography of every pro from NIS_PRO_BIOS, in eProChallengePros order.
void NISBackEnd::Init()
{
    int i = 0;
    // The string ids are stringized; so is the profile name, quotes included. i++ inside the last
    // call, as the binary computes that destination first and increments after the call.
#define NIS_SET_PRO_BIO(pro, name, hometown, isGoofy, profileName) \
    mPros[i].mPro = Challenge::pro; \
    rw::core::stdc::Snprintf(mPros[i].mName, sizeof(mPros[i].mName), "%s", #name); \
    rw::core::stdc::Snprintf(mPros[i].mHometown, sizeof(mPros[i].mHometown), "%s", #hometown); \
    mPros[i].mIsGoofy = isGoofy; \
    rw::core::stdc::Snprintf(mPros[i++].mProfileName, sizeof(mPros[0].mProfileName), "%s", #profileName);
    NIS_PRO_BIOS(NIS_SET_PRO_BIO)
#undef NIS_SET_PRO_BIO

    XCORE_ASSERT(i == Challenge::eProChallengePros_Count);
}

// 0x83871EF0
void NISBackEnd::Purge()
{
}
// 0x83871EF8
const char *NISBackEnd::GetProName(Sk8::Challenge::eProChallengePros pro) const
{
    XCORE_ASSERT(pro >= 0 && pro < Challenge::eProChallengePros_Count);
    return mPros[pro].mName;
}

// 0x83871F68
const char *NISBackEnd::GetHometown(Sk8::Challenge::eProChallengePros pro) const
{
    XCORE_ASSERT(pro >= 0 && pro < Challenge::eProChallengePros_Count);
    return mPros[pro].mHometown;
}

// 0x83871FD8
bool NISBackEnd::GetIsGoofy(Sk8::Challenge::eProChallengePros pro) const
{
    XCORE_ASSERT(pro >= 0 && pro < Challenge::eProChallengePros_Count);
    return mPros[pro].mIsGoofy;
}

// 0x83872048
const char *NISBackEnd::GetProProfileName(Sk8::Challenge::eProChallengePros pro) const
{
    XCORE_ASSERT(pro >= 0 && pro < Challenge::eProChallengePros_Count);
    return mPros[pro].mProfileName;
}

} // namespace BE
} // namespace Sk8
