// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The NIS back end module: the pros' biographies (name, hometown, stance, character profile) for the NIS and
/// the pro challenges.

#ifndef BE_BE_NIS_H
#define BE_BE_NIS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "challenge/challengestatus.h"
#include "main/simpres/simthreadbroadcaster.h"
/// The pros' biographies, one X(pro, name string id, hometown string id, goofy, profile name)
/// entry each, in eProChallengePros order. NISBackEnd::Init expands it on one line (its line table
/// has all 20 entries on one line); the original list probably lived in sk8extern's
/// challenge/pro/prochallengepros.h, which be_lib includes.
#define NIS_PRO_BIOS(X) \
    X(eProChallengePro_Ladd, ID_CHEAT_PROSKATER14, ID_CHEAT_PRODETAIL_LOCATION6, false, "pj_ladd") \
    X(eProChallengePro_Rodriquez, ID_CHEAT_PROSKATER17, ID_CHEAT_PRODETAIL_LOCATION11, true, "paul_rodriguez") \
    X(eProChallengePro_Duffy, ID_CHEAT_PROSKATER07, ID_CHEAT_PRODETAIL_LOCATION6, true, "pat_duffy") \
    X(eProChallengePro_Cole, ID_CHEAT_PROSKATER05, ID_CHEAT_PRODETAIL_LOCATION4, false, "chris_cole") \
    X(eProChallengePro_Dill, ID_CHEAT_PROSKATER06, ID_CHEAT_PRODETAIL_LOCATION5, false, "jason_dill") \
    X(eProChallengePro_Caroll, ID_CHEAT_PROSKATER03, ID_CHEAT_PRODETAIL_LOCATION2, true, "mike_carroll") \
    X(eProChallengePro_Gonzales, ID_CHEAT_PROSKATER10, ID_CHEAT_PRODETAIL_LOCATION5, true, "mark_gonzales") \
    X(eProChallengePro_Way, ID_CHEAT_PROSKATER19, ID_CHEAT_PRODETAIL_LOCATION13, false, "danny_way") \
    X(eProChallengePro_Haslam, ID_CHEAT_PROSKATER11, ID_CHEAT_PRODETAIL_LOCATION3, true, "chris_haslam") \
    X(eProChallengePro_Chalmers, ID_CHEAT_PROSKATER04, ID_CHEAT_PRODETAIL_LOCATION3, true, "alex_chalmers") \
    X(eProChallengePro_Gallant, ID_CHEAT_PROSKATER09, ID_CHEAT_PRODETAIL_LOCATION7, true, "ryan_gallant") \
    X(eProChallengePro_Mackay, ID_CHEAT_PROSKATER15, ID_CHEAT_PRODETAIL_LOCATION3, true, "colin_mackay") \
    X(eProChallengePro_Smith, ID_CHEAT_PROSKATER18, ID_CHEAT_PRODETAIL_LOCATION12, false, "ryan_smith") \
    X(eProChallengePro_Kennedy, ID_CHEAT_PROSKATER13, ID_CHEAT_PRODETAIL_LOCATION9, false, "terry_kennedy") \
    X(eProChallengePro_Hsu, ID_CHEAT_PROSKATER12, ID_CHEAT_PRODETAIL_LOCATION8, true, "jerry_hsu") \
    X(eProChallengePro_Dyrdek, ID_CHEAT_PROSKATER08, ID_CHEAT_PRODETAIL_LOCATION6, true, "rob_dyrdek") \
    X(eProChallengePro_Boykin, ID_CHEAT_PROSKATER20, ID_CHEAT_PRODETAIL_LOCATION6, true, "chris_boykin") \
    X(eProChallengePro_Rattray, ID_CHEAT_PROSKATER16, ID_CHEAT_PRODETAIL_LOCATION10, false, "john_rattray") \
    X(eProChallengePro_Boulala, ID_CHEAT_PROSKATER01, ID_CHEAT_PRODETAIL_LOCATION1, true, "ali_boulala") \
    X(eProChallengePro_Busenitz, ID_CHEAT_PROSKATER02, ID_CHEAT_PRODETAIL_LOCATION2, true, "dennis_busenitz")

namespace Sk8 {
namespace BE {

/// Biography of one pro (104 bytes): name, hometown, whether the pro rides goofy, and the character profile.
struct ProBio
{
    Sk8::Challenge::eProChallengePros mPro;
    char mName[32];
    char mHometown[32];
    bool mIsGoofy;
    char mProfileName[32];

    // 0x838E5968
    ProBio()
        : mPro(Sk8::Challenge::eProChallengePros_Count)
    {
    }
};

/// The NIS back end module (BE_MODULE_NIS): the biographies of the 20 pros, by eProChallengePros.
class NISBackEnd : public IBackEndModule
{
    ProBio mPros[20];

public:
    // 0x838E5908
    NISBackEnd()
        : IBackEndModule(BE_MODULE_NIS)
    {
    }

    // 0x838E59C8
    virtual ~NISBackEnd()
    {
    }

    virtual void Init();

    virtual void Purge();

    const char *GetProName(Sk8::Challenge::eProChallengePros pro) const;

    const char *GetHometown(Sk8::Challenge::eProChallengePros pro) const;

    bool GetIsGoofy(Sk8::Challenge::eProChallengePros pro) const;

    const char *GetProProfileName(Sk8::Challenge::eProChallengePros pro) const;
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_NIS_H
