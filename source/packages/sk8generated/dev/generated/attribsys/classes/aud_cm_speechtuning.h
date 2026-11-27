// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_cm_speechtuning: generated accessors for the "aud_cm_speechtuning" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_CM_SPEECHTUNING_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_CM_SPEECHTUNING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/voicereflections.h"
#include "challenge/challengestatus.h"

namespace Attrib {
namespace Gen {

/// Cameraman speech tuning (kEnableCMSpeech; the cameraman's speech events are SPCHType_2_EventID):
/// idle and absence times, chase distances and periods (getting away, getting close, chase too
/// long), the minimum positive reaction score, the end-of-challenge greet cooldown, the minimum
/// NPC, vehicle and head impact forces, the pro greet and recognition distances, and the tuning of
/// each speech event (Event_Tuning: Sk8::Audio::CMSpeechRefSpec); created by
/// Sk8::Audio::Sk8SpeechSystem and Sk8::GlobalAttributeCollection (aud_cm_speechtuning_default),
/// read by Sk8::Audio::AudioSystem, Sk8SpeechSystem, SFXObj_Contacts and SFXObj_PedestrianSpeech.
class aud_cm_speechtuning : private Attrib::Instance
{
    typedef float TypeOf_AbsenceTime;
    typedef float TypeOf_ChaseGettingAwayDistance;
    typedef float TypeOf_ChaseGettingAwayPeriod;
    typedef float TypeOf_ChaseGettingCloseDistance;
    typedef float TypeOf_ChaseGettingClosePeriod;
    typedef float TypeOf_ChaseTooLongPeriod;
    typedef float TypeOf_ChaseTooLongTime;
    typedef float TypeOf_CMPositiveReactionScore;
    typedef float TypeOf_EndOfChallengeGreetCooldown;
    typedef Sk8::Audio::CMSpeechRefSpec TypeOf_Event_Tuning;
    typedef float TypeOf_GetMinNPCImpactForce;
    typedef float TypeOf_GetMinVehicleImpactForce;
    typedef float TypeOf_HeadImpact_Min_Force;
    typedef float TypeOf_IdleTime;
    typedef float TypeOf_ProGreet_Min_Distance;
    typedef float TypeOf_ProRecognition_Min_Distance;
    typedef float TypeOf_ProRecognition_Reset_Distance;

public:
    // 0x828B8930
    static unsigned __int64 ClassKey()
    {
        return 0x58028E80FA4BB2F1ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AC938
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_cm_speechtuning");
    }

    static void operator delete(void *, void *);

    // 0x830AC9B0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_cm_speechtuning");
    }

    // 0x830ACA30
    aud_cm_speechtuning(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_cm_speechtuning(const Attrib::RefSpec &, unsigned int);

    aud_cm_speechtuning(const Attrib::Instance &);

    // 0x828B88E0
    aud_cm_speechtuning(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828B8920
    ~aud_cm_speechtuning()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CC998
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828B8928
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_cm_speechtuning &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_cm_speechtuning &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_cm_speechtuning &) const;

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

    // 0x828B8950
    const float &AbsenceTime() const
    {
        const TypeOf_AbsenceTime *value = static_cast<const TypeOf_AbsenceTime *>(GetAttributePointer(0x035C68919FECE005ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AbsenceTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_AbsenceTime)));
    }

    bool AbsenceTime(float &) const;

    bool AbsenceTime(Attrib::TAttrib<float> &) const;

    bool Set_AbsenceTime(const float &);

    // 0x82907A28
    const float &ChaseGettingAwayDistance() const
    {
        const TypeOf_ChaseGettingAwayDistance *value = static_cast<const TypeOf_ChaseGettingAwayDistance *>(GetAttributePointer(0x1098AA46C18E36CAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ChaseGettingAwayDistance *>(Attrib::DefaultDataArea(sizeof(TypeOf_ChaseGettingAwayDistance)));
    }

    bool ChaseGettingAwayDistance(float &) const;

    bool ChaseGettingAwayDistance(Attrib::TAttrib<float> &) const;

    bool Set_ChaseGettingAwayDistance(const float &);

    const float &ChaseGettingAwayPeriod() const;

    bool ChaseGettingAwayPeriod(float &) const;

    bool ChaseGettingAwayPeriod(Attrib::TAttrib<float> &) const;

    bool Set_ChaseGettingAwayPeriod(const float &);

    // 0x82907A88
    const float &ChaseGettingCloseDistance() const
    {
        const TypeOf_ChaseGettingCloseDistance *value = static_cast<const TypeOf_ChaseGettingCloseDistance *>(GetAttributePointer(0x9F9B441977A56327ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ChaseGettingCloseDistance *>(Attrib::DefaultDataArea(sizeof(TypeOf_ChaseGettingCloseDistance)));
    }

    bool ChaseGettingCloseDistance(float &) const;

    bool ChaseGettingCloseDistance(Attrib::TAttrib<float> &) const;

    bool Set_ChaseGettingCloseDistance(const float &);

    const float &ChaseGettingClosePeriod() const;

    bool ChaseGettingClosePeriod(float &) const;

    bool ChaseGettingClosePeriod(Attrib::TAttrib<float> &) const;

    bool Set_ChaseGettingClosePeriod(const float &);

    const float &ChaseTooLongPeriod() const;

    bool ChaseTooLongPeriod(float &) const;

    bool ChaseTooLongPeriod(Attrib::TAttrib<float> &) const;

    bool Set_ChaseTooLongPeriod(const float &);

    // 0x82907AE8
    const float &ChaseTooLongTime() const
    {
        const TypeOf_ChaseTooLongTime *value = static_cast<const TypeOf_ChaseTooLongTime *>(GetAttributePointer(0x2B961CE32BC9BEC8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ChaseTooLongTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_ChaseTooLongTime)));
    }

    bool ChaseTooLongTime(float &) const;

    bool ChaseTooLongTime(Attrib::TAttrib<float> &) const;

    bool Set_ChaseTooLongTime(const float &);

    // 0x828B89B0
    const float &CMPositiveReactionScore(unsigned int index) const
    {
        const TypeOf_CMPositiveReactionScore *value = static_cast<const TypeOf_CMPositiveReactionScore *>(GetAttributePointer(0x2F8B4A7875919373ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_CMPositiveReactionScore *>(Attrib::DefaultDataArea(sizeof(TypeOf_CMPositiveReactionScore)));
    }

    bool CMPositiveReactionScore(float &, unsigned int) const;

    bool CMPositiveReactionScore(Attrib::TAttrib<float> &) const;

    unsigned int Num_CMPositiveReactionScore() const;

    bool Set_CMPositiveReactionScore(const float &, unsigned int);

    // 0x828B8A10
    const float &EndOfChallengeGreetCooldown() const
    {
        const TypeOf_EndOfChallengeGreetCooldown *value = static_cast<const TypeOf_EndOfChallengeGreetCooldown *>(GetAttributePointer(0xA085124262A4EA05ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_EndOfChallengeGreetCooldown *>(Attrib::DefaultDataArea(sizeof(TypeOf_EndOfChallengeGreetCooldown)));
    }

    bool EndOfChallengeGreetCooldown(float &) const;

    bool EndOfChallengeGreetCooldown(Attrib::TAttrib<float> &) const;

    bool Set_EndOfChallengeGreetCooldown(const float &);

    // 0x828B8A70
    const Sk8::Audio::CMSpeechRefSpec &Event_Tuning(unsigned int index) const
    {
        const TypeOf_Event_Tuning *value = static_cast<const TypeOf_Event_Tuning *>(GetAttributePointer(0x6921FD8EB71E5E8Full, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Event_Tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_Event_Tuning)));
    }

    bool Event_Tuning(Sk8::Audio::CMSpeechRefSpec &, unsigned int) const;

    bool Event_Tuning(Attrib::TAttrib<Sk8::Audio::CMSpeechRefSpec> &) const;

    // 0x828B8AD0
    unsigned int Num_Event_Tuning() const
    {
        return Get(0x6921FD8EB71E5E8Full).GetLength();
    }

    bool Set_Event_Tuning(const Sk8::Audio::CMSpeechRefSpec &, unsigned int);

    // 0x82907B48
    const float &GetMinNPCImpactForce() const
    {
        const TypeOf_GetMinNPCImpactForce *value = static_cast<const TypeOf_GetMinNPCImpactForce *>(GetAttributePointer(0x359EC8EF52598AA8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GetMinNPCImpactForce *>(Attrib::DefaultDataArea(sizeof(TypeOf_GetMinNPCImpactForce)));
    }

    bool GetMinNPCImpactForce(float &) const;

    bool GetMinNPCImpactForce(Attrib::TAttrib<float> &) const;

    bool Set_GetMinNPCImpactForce(const float &);

    // 0x82907BA8
    const float &GetMinVehicleImpactForce() const
    {
        const TypeOf_GetMinVehicleImpactForce *value = static_cast<const TypeOf_GetMinVehicleImpactForce *>(GetAttributePointer(0x7503A1AD356BFCCDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GetMinVehicleImpactForce *>(Attrib::DefaultDataArea(sizeof(TypeOf_GetMinVehicleImpactForce)));
    }

    bool GetMinVehicleImpactForce(float &) const;

    bool GetMinVehicleImpactForce(Attrib::TAttrib<float> &) const;

    bool Set_GetMinVehicleImpactForce(const float &);

    // 0x82907C08
    const float &HeadImpact_Min_Force() const
    {
        const TypeOf_HeadImpact_Min_Force *value = static_cast<const TypeOf_HeadImpact_Min_Force *>(GetAttributePointer(0xFC2CACAA802A674Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HeadImpact_Min_Force *>(Attrib::DefaultDataArea(sizeof(TypeOf_HeadImpact_Min_Force)));
    }

    bool HeadImpact_Min_Force(float &) const;

    bool HeadImpact_Min_Force(Attrib::TAttrib<float> &) const;

    bool Set_HeadImpact_Min_Force(const float &);

    // 0x828B8B70
    const float &IdleTime() const
    {
        const TypeOf_IdleTime *value = static_cast<const TypeOf_IdleTime *>(GetAttributePointer(0x10B0665223972207ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_IdleTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_IdleTime)));
    }

    bool IdleTime(float &) const;

    bool IdleTime(Attrib::TAttrib<float> &) const;

    bool Set_IdleTime(const float &);

    // 0x82907C68
    const float &ProGreet_Min_Distance() const
    {
        const TypeOf_ProGreet_Min_Distance *value = static_cast<const TypeOf_ProGreet_Min_Distance *>(GetAttributePointer(0x27E9B15AD1CC5E9Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ProGreet_Min_Distance *>(Attrib::DefaultDataArea(sizeof(TypeOf_ProGreet_Min_Distance)));
    }

    bool ProGreet_Min_Distance(float &) const;

    bool ProGreet_Min_Distance(Attrib::TAttrib<float> &) const;

    bool Set_ProGreet_Min_Distance(const float &);

    // 0x82907CC8
    const float &ProRecognition_Min_Distance() const
    {
        const TypeOf_ProRecognition_Min_Distance *value = static_cast<const TypeOf_ProRecognition_Min_Distance *>(GetAttributePointer(0x6845A30C013132F6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ProRecognition_Min_Distance *>(Attrib::DefaultDataArea(sizeof(TypeOf_ProRecognition_Min_Distance)));
    }

    bool ProRecognition_Min_Distance(float &) const;

    bool ProRecognition_Min_Distance(Attrib::TAttrib<float> &) const;

    bool Set_ProRecognition_Min_Distance(const float &);

    const float &ProRecognition_Reset_Distance() const;

    bool ProRecognition_Reset_Distance(float &) const;

    bool ProRecognition_Reset_Distance(Attrib::TAttrib<float> &) const;

    bool Set_ProRecognition_Reset_Distance(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_cm_speechtuning &ConvertFromInstance(const Attrib::Instance &);

    static aud_cm_speechtuning &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_CM_SPEECHTUNING_H
