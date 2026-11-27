// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::ai_characters: generated accessors for the "ai_characters" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AI_CHARACTERS_H
#define GENERATED_ATTRIBSYS_CLASSES_AI_CHARACTERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "sk8extern/challengeprereq/types/challengeprereqreflecttypes.h"
#include "audio/music/musictasks.h"
#include "challenge/challengestatus.h"
#include "generated/attribsys/classes/ai_character_groups.h"
namespace Attrib {
namespace Gen {

/// An AI challenge character: its name and localized name string IDs (Name_HALID_Long,
/// Name_HALID_Short), model and CAC recipe (ai_character_model), AI skater profile
/// (ai_character_profile), audio character and announcer IDs, challenge levels and theme, which
/// challenge types it takes part in (do_skate, do_jam, do_demo, ...), megaramp score range and
/// wipeout chance; read by Sk8::Challenge::ChallengeAIManager (CheckCharacterValidity,
/// CheckGenericPlayerName, GetCharacterModel, GetCharacterRecipe).
class ai_characters : private Attrib::Instance
{
    typedef Sk8::Challenge::tModelInfo TypeOf_ai_character_model;
    typedef const char *TypeOf_ai_character_name;
    typedef Attrib::RefSpec TypeOf_ai_character_profile;
    typedef ChallengePrereq::eChallengeLevel TypeOf_AnitHeroLevel;
    typedef Sk8::Audio::eSk8Characters TypeOf_aud_character;
    typedef short TypeOf_AudioAnnouncerCAIisLeader;
    typedef Sk8::Audio::eSk8Spch_Announcer_ID TypeOf_AudioAnnouncerID;
    typedef short TypeOf_AudioXGamesCAIisLeader;
    typedef bool TypeOf_do_best_trick;
    typedef bool TypeOf_do_deathrace;
    typedef bool TypeOf_do_demo;
    typedef bool TypeOf_do_jam;
    typedef bool TypeOf_do_skate;
    typedef bool TypeOf_do_xgames_megaramp;
    typedef bool TypeOf_do_xgames_streetskating;
    typedef ChallengePrereq::eChallengeLevel TypeOf_HeroLevel;
    typedef ChallengePrereq::eChallengePath TypeOf_MajorTheme;
    typedef float TypeOf_Megaramp_Score_Max;
    typedef float TypeOf_Megaramp_Score_Min;
    typedef unsigned char TypeOf_Megaramp_WipeOutChance;
    typedef const char *TypeOf_name;
    typedef const char *TypeOf_Name_HALID_Long;
    typedef const char *TypeOf_Name_HALID_Short;
    typedef short TypeOf_PercentageWillDoABDTrick;
    typedef unsigned char TypeOf_ProgressionStep;

public:
    // 0x829E5F58
    static unsigned __int64 ClassKey()
    {
        return 0xE57478F796EBC28Cull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x829EA9C8
    ai_characters(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    // 0x829E5F10
    ai_characters(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    ai_characters(const Attrib::Instance &);

    // 0x829E5ED0
    ai_characters(const ai_characters &src)
        : Attrib::Instance(src)
    {
    }

    ai_characters(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x829E5F50
    ~ai_characters()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const ai_characters &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const ai_characters &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const ai_characters &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    const Sk8::Challenge::tModelInfo &ai_character_model() const;

    // 0x829E5F78
    bool ai_character_model(Sk8::Challenge::tModelInfo &result) const
    {
        const void *value = GetAttributePointer(0xAE4FDF3D3F5AFCB2ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_ai_character_model *>(value);
            return true;
        }
        return false;
    }

    bool ai_character_model(Attrib::TAttrib<Sk8::Challenge::tModelInfo> &) const;

    bool Set_ai_character_model(const Sk8::Challenge::tModelInfo &);

    const char *const &ai_character_name() const;

    // 0x829E6008
    bool ai_character_name(const char *&result) const
    {
        const void *value = GetAttributePointer(0x49E091349C88E0CAull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_ai_character_name *>(value);
            return true;
        }
        return false;
    }

    bool ai_character_name(Attrib::TAttrib<char const *> &) const;

    bool Set_ai_character_name(const char *const &);

    // 0x829E6098
    const Attrib::RefSpec &ai_character_profile() const
    {
        const TypeOf_ai_character_profile *value = static_cast<const TypeOf_ai_character_profile *>(GetAttributePointer(0x1540C7101EAEF5A6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ai_character_profile *>(Attrib::DefaultDataArea(sizeof(TypeOf_ai_character_profile)));
    }

    bool ai_character_profile(Attrib::RefSpec &) const;

    bool ai_character_profile(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_ai_character_profile(const Attrib::RefSpec &);

    const ChallengePrereq::eChallengeLevel &AnitHeroLevel() const;

    bool AnitHeroLevel(ChallengePrereq::eChallengeLevel &) const;

    bool AnitHeroLevel(Attrib::TAttrib<enum ChallengePrereq::eChallengeLevel> &) const;

    bool Set_AnitHeroLevel(const ChallengePrereq::eChallengeLevel &);

    // 0x829E60F8
    const Sk8::Audio::eSk8Characters &aud_character() const
    {
        const TypeOf_aud_character *value = static_cast<const TypeOf_aud_character *>(GetAttributePointer(0xA79D1DE720D683F8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_aud_character *>(Attrib::DefaultDataArea(sizeof(TypeOf_aud_character)));
    }

    bool aud_character(Sk8::Audio::eSk8Characters &) const;

    bool aud_character(Attrib::TAttrib<enum Sk8::Audio::eSk8Characters> &) const;

    bool Set_aud_character(const Sk8::Audio::eSk8Characters &);

    // 0x829E6158
    const short &AudioAnnouncerCAIisLeader(unsigned int index) const
    {
        const TypeOf_AudioAnnouncerCAIisLeader *value = static_cast<const TypeOf_AudioAnnouncerCAIisLeader *>(GetAttributePointer(0x9A185C79AB282B3Dull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AudioAnnouncerCAIisLeader *>(Attrib::DefaultDataArea(sizeof(TypeOf_AudioAnnouncerCAIisLeader)));
    }

    bool AudioAnnouncerCAIisLeader(short &, unsigned int) const;

    bool AudioAnnouncerCAIisLeader(Attrib::TAttrib<short> &) const;

    // 0x829E61B8
    unsigned int Num_AudioAnnouncerCAIisLeader() const
    {
        return Get(0x9A185C79AB282B3Dull).GetLength();
    }

    bool Set_AudioAnnouncerCAIisLeader(const short &, unsigned int);

    // 0x829E6228
    const Sk8::Audio::eSk8Spch_Announcer_ID &AudioAnnouncerID() const
    {
        const TypeOf_AudioAnnouncerID *value = static_cast<const TypeOf_AudioAnnouncerID *>(GetAttributePointer(0xB1FE0974EC75DB80ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AudioAnnouncerID *>(Attrib::DefaultDataArea(sizeof(TypeOf_AudioAnnouncerID)));
    }

    bool AudioAnnouncerID(Sk8::Audio::eSk8Spch_Announcer_ID &) const;

    bool AudioAnnouncerID(Attrib::TAttrib<enum Sk8::Audio::eSk8Spch_Announcer_ID> &) const;

    bool Set_AudioAnnouncerID(const Sk8::Audio::eSk8Spch_Announcer_ID &);

    // 0x829E6288
    const short &AudioXGamesCAIisLeader(unsigned int index) const
    {
        const TypeOf_AudioXGamesCAIisLeader *value = static_cast<const TypeOf_AudioXGamesCAIisLeader *>(GetAttributePointer(0x27F84EDCABC64585ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AudioXGamesCAIisLeader *>(Attrib::DefaultDataArea(sizeof(TypeOf_AudioXGamesCAIisLeader)));
    }

    bool AudioXGamesCAIisLeader(short &, unsigned int) const;

    bool AudioXGamesCAIisLeader(Attrib::TAttrib<short> &) const;

    // 0x829E62E8
    unsigned int Num_AudioXGamesCAIisLeader() const
    {
        return Get(0x27F84EDCABC64585ull).GetLength();
    }

    bool Set_AudioXGamesCAIisLeader(const short &, unsigned int);

    // 0x829E6358
    const bool &do_best_trick() const
    {
        const TypeOf_do_best_trick *value = static_cast<const TypeOf_do_best_trick *>(GetAttributePointer(0x9B98C32FACC5EED4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_do_best_trick *>(Attrib::DefaultDataArea(sizeof(TypeOf_do_best_trick)));
    }

    bool do_best_trick(bool &) const;

    bool do_best_trick(Attrib::TAttrib<bool> &) const;

    bool Set_do_best_trick(const bool &);

    // 0x829E63B8
    const bool &do_deathrace() const
    {
        const TypeOf_do_deathrace *value = static_cast<const TypeOf_do_deathrace *>(GetAttributePointer(0x9CB3D4CFAA41A187ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_do_deathrace *>(Attrib::DefaultDataArea(sizeof(TypeOf_do_deathrace)));
    }

    bool do_deathrace(bool &) const;

    bool do_deathrace(Attrib::TAttrib<bool> &) const;

    bool Set_do_deathrace(const bool &);

    // 0x829E6418
    const bool &do_demo() const
    {
        const TypeOf_do_demo *value = static_cast<const TypeOf_do_demo *>(GetAttributePointer(0xBD5FE241AC8A31B0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_do_demo *>(Attrib::DefaultDataArea(sizeof(TypeOf_do_demo)));
    }

    bool do_demo(bool &) const;

    bool do_demo(Attrib::TAttrib<bool> &) const;

    bool Set_do_demo(const bool &);

    // 0x829E6478
    const bool &do_jam() const
    {
        const TypeOf_do_jam *value = static_cast<const TypeOf_do_jam *>(GetAttributePointer(0x6BCA82B3985875AFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_do_jam *>(Attrib::DefaultDataArea(sizeof(TypeOf_do_jam)));
    }

    bool do_jam(bool &) const;

    bool do_jam(Attrib::TAttrib<bool> &) const;

    bool Set_do_jam(const bool &);

    // 0x829E64D8
    const bool &do_skate() const
    {
        const TypeOf_do_skate *value = static_cast<const TypeOf_do_skate *>(GetAttributePointer(0x68ED2848121A8C82ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_do_skate *>(Attrib::DefaultDataArea(sizeof(TypeOf_do_skate)));
    }

    bool do_skate(bool &) const;

    bool do_skate(Attrib::TAttrib<bool> &) const;

    bool Set_do_skate(const bool &);

    // 0x829E6538
    const bool &do_xgames_megaramp() const
    {
        const TypeOf_do_xgames_megaramp *value = static_cast<const TypeOf_do_xgames_megaramp *>(GetAttributePointer(0x2990832800C09224ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_do_xgames_megaramp *>(Attrib::DefaultDataArea(sizeof(TypeOf_do_xgames_megaramp)));
    }

    bool do_xgames_megaramp(bool &) const;

    bool do_xgames_megaramp(Attrib::TAttrib<bool> &) const;

    bool Set_do_xgames_megaramp(const bool &);

    // 0x829E6598
    const bool &do_xgames_streetskating() const
    {
        const TypeOf_do_xgames_streetskating *value = static_cast<const TypeOf_do_xgames_streetskating *>(GetAttributePointer(0x922C28CE68AD1B28ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_do_xgames_streetskating *>(Attrib::DefaultDataArea(sizeof(TypeOf_do_xgames_streetskating)));
    }

    bool do_xgames_streetskating(bool &) const;

    bool do_xgames_streetskating(Attrib::TAttrib<bool> &) const;

    bool Set_do_xgames_streetskating(const bool &);

    const ChallengePrereq::eChallengeLevel &HeroLevel() const;

    bool HeroLevel(ChallengePrereq::eChallengeLevel &) const;

    bool HeroLevel(Attrib::TAttrib<enum ChallengePrereq::eChallengeLevel> &) const;

    bool Set_HeroLevel(const ChallengePrereq::eChallengeLevel &);

    const ChallengePrereq::eChallengePath &MajorTheme() const;

    bool MajorTheme(ChallengePrereq::eChallengePath &) const;

    bool MajorTheme(Attrib::TAttrib<enum ChallengePrereq::eChallengePath> &) const;

    bool Set_MajorTheme(const ChallengePrereq::eChallengePath &);

    const float &Megaramp_Score_Max() const;

    // 0x829E65F8
    bool Megaramp_Score_Max(float &result) const
    {
        const void *value = GetAttributePointer(0x0661545F51D07377ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_Megaramp_Score_Max *>(value);
            return true;
        }
        return false;
    }

    bool Megaramp_Score_Max(Attrib::TAttrib<float> &) const;

    bool Set_Megaramp_Score_Max(const float &);

    const float &Megaramp_Score_Min() const;

    // 0x829E6688
    bool Megaramp_Score_Min(float &result) const
    {
        const void *value = GetAttributePointer(0x9CDF8BF2F229AE55ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_Megaramp_Score_Min *>(value);
            return true;
        }
        return false;
    }

    bool Megaramp_Score_Min(Attrib::TAttrib<float> &) const;

    bool Set_Megaramp_Score_Min(const float &);

    const unsigned char &Megaramp_WipeOutChance() const;

    // 0x829E6718
    bool Megaramp_WipeOutChance(unsigned char &result) const
    {
        const void *value = GetAttributePointer(0xD9DB8BA1FF04CE8Cull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_Megaramp_WipeOutChance *>(value);
            return true;
        }
        return false;
    }

    bool Megaramp_WipeOutChance(Attrib::TAttrib<unsigned char> &) const;

    bool Set_Megaramp_WipeOutChance(const unsigned char &);

    const char *const &name() const;

    // 0x829E67A8
    bool name(const char *&result) const
    {
        const void *value = GetAttributePointer(0x9762E24B44E4FF5Aull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_name *>(value);
            return true;
        }
        return false;
    }

    bool name(Attrib::TAttrib<char const *> &) const;

    bool Set_name(const char *const &);

    const char *const &Name_HALID_Long() const;

    // 0x829E6838
    bool Name_HALID_Long(const char *&result) const
    {
        const void *value = GetAttributePointer(0xF515336391215B3Bull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_Name_HALID_Long *>(value);
            return true;
        }
        return false;
    }

    bool Name_HALID_Long(Attrib::TAttrib<char const *> &) const;

    bool Set_Name_HALID_Long(const char *const &);

    const char *const &Name_HALID_Short() const;

    // 0x829E68C8
    bool Name_HALID_Short(const char *&result) const
    {
        const void *value = GetAttributePointer(0xB95F05E301B01FFBull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_Name_HALID_Short *>(value);
            return true;
        }
        return false;
    }

    bool Name_HALID_Short(Attrib::TAttrib<char const *> &) const;

    bool Set_Name_HALID_Short(const char *const &);

    // 0x829E6958
    const short &PercentageWillDoABDTrick() const
    {
        const TypeOf_PercentageWillDoABDTrick *value = static_cast<const TypeOf_PercentageWillDoABDTrick *>(GetAttributePointer(0xCCD014669DD09FCBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PercentageWillDoABDTrick *>(Attrib::DefaultDataArea(sizeof(TypeOf_PercentageWillDoABDTrick)));
    }

    bool PercentageWillDoABDTrick(short &) const;

    bool PercentageWillDoABDTrick(Attrib::TAttrib<short> &) const;

    bool Set_PercentageWillDoABDTrick(const short &);

    const unsigned char &ProgressionStep() const;

    bool ProgressionStep(unsigned char &) const;

    bool ProgressionStep(Attrib::TAttrib<unsigned char> &) const;

    bool Set_ProgressionStep(const unsigned char &);

private:
    static unsigned int GetLayoutSize();

    static const ai_characters &ConvertFromInstance(const Attrib::Instance &);

    static ai_characters &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AI_CHARACTERS_H
