// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_collisions: generated accessors for the "aud_collisions" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_COLLISIONS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_COLLISIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of skater collisions: force thresholds per sound level for body, torso, board, face
/// hits and bone cracks, frames without a repeat, body slide speeds, and the volume table by
/// impactor and impacted hardness (read by Sk8::Audio::AudioSystem and SFXObj_Clothing).
class aud_collisions : private Attrib::Instance
{
    typedef bool TypeOf_AddInTorsoOnL3;
    typedef bool TypeOf_BodySlideEnabled;
    typedef Sk8::Audio::eAudioMaterialTypes TypeOf_Debug_Material;
    typedef float TypeOf_ImpactorHardImpactedHard;
    typedef float TypeOf_ImpactorHardImpactedMedium;
    typedef float TypeOf_ImpactorHardImpactedSoft;
    typedef float TypeOf_ImpactorMediumImpactedHard;
    typedef float TypeOf_ImpactorMediumImpactedMedium;
    typedef float TypeOf_ImpactorMediumImpactedSoft;
    typedef float TypeOf_ImpactorSoftImpactedHard;
    typedef float TypeOf_ImpactorSoftImpactedMedium;
    typedef float TypeOf_ImpactorSoftImpactedSoft;
    typedef float TypeOf_Max_Tumble_Speed_ForSlide;
    typedef float TypeOf_MaxForceForBoardL3;
    typedef float TypeOf_MaxForceForBoardL4;
    typedef float TypeOf_MaxForceForBoneCrackBig;
    typedef float TypeOf_MaxForceForBoneCrackSmall;
    typedef float TypeOf_MaxForceForBoneSnap;
    typedef float TypeOf_MaxForceForFaceHitL1;
    typedef float TypeOf_MaxForceForFaceHitL3;
    typedef float TypeOf_MaxForceForL3;
    typedef float TypeOf_MaxForceForL4;
    typedef float TypeOf_MaxForceForTorsoL3;
    typedef float TypeOf_MaxForceForTorsoL4;
    typedef float TypeOf_MinForceForBoardCollision;
    typedef float TypeOf_MinForceForBoardL3;
    typedef float TypeOf_MinForceForBoardL4;
    typedef float TypeOf_MinForceForBoneCrackBig;
    typedef float TypeOf_MinForceForBoneCrackSmall;
    typedef float TypeOf_MinForceForBoneSnap;
    typedef float TypeOf_MinForceForCollision;
    typedef float TypeOf_MinForceForFaceHitL1;
    typedef float TypeOf_MinForceForFaceHitL3;
    typedef float TypeOf_MinForceForL3;
    typedef float TypeOf_MinForceForL4;
    typedef float TypeOf_MinForceForTorsoCollision;
    typedef float TypeOf_MinForceForTorsoL3;
    typedef float TypeOf_MinForceForTorsoL4;
    typedef int TypeOf_NumFramesOfNoBoardCollision;
    typedef int TypeOf_NumFramesOfNoCollision;
    typedef int TypeOf_NumFramesOfNoTorsoCollision;
    typedef bool TypeOf_PlayBoardCollide;
    typedef bool TypeOf_PlayBodyCloth;
    typedef bool TypeOf_PlayBodyCollide;
    typedef bool TypeOf_PlayBodySweetners;
    typedef int TypeOf_Slide_DecayValue;
    typedef float TypeOf_Slide_MaxExpectedSpeedPlayer;
    typedef int TypeOf_Slide_MinSpeedForSlideStart;
    typedef int TypeOf_Slide_MinSpeedForSlideStop;
    typedef float TypeOf_Slide_NumFramesDelayStart;
    typedef int TypeOf_Slide_TimeIncrement;

public:
    // 0x830A2420
    static unsigned __int64 ClassKey()
    {
        return 0x6EBA5BCD3E38A98Aull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AC378
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_collisions");
    }

    static void operator delete(void *, void *);

    // 0x830AC3F0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_collisions");
    }

    // 0x830AC470
    aud_collisions(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_collisions(const Attrib::RefSpec &, unsigned int);

    aud_collisions(const Attrib::Instance &);

    aud_collisions(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2418
    ~aud_collisions()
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

    const aud_collisions &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_collisions &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_collisions &) const;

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

    // 0x82913030
    const bool &AddInTorsoOnL3() const
    {
        const TypeOf_AddInTorsoOnL3 *value = static_cast<const TypeOf_AddInTorsoOnL3 *>(GetAttributePointer(0xC54A6BF7755AA7D7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AddInTorsoOnL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_AddInTorsoOnL3)));
    }

    bool AddInTorsoOnL3(bool &) const;

    bool AddInTorsoOnL3(Attrib::TAttrib<bool> &) const;

    bool Set_AddInTorsoOnL3(const bool &);

    // 0x82913090
    const bool &BodySlideEnabled() const
    {
        const TypeOf_BodySlideEnabled *value = static_cast<const TypeOf_BodySlideEnabled *>(GetAttributePointer(0x76BE385BAB3182B7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BodySlideEnabled *>(Attrib::DefaultDataArea(sizeof(TypeOf_BodySlideEnabled)));
    }

    bool BodySlideEnabled(bool &) const;

    bool BodySlideEnabled(Attrib::TAttrib<bool> &) const;

    bool Set_BodySlideEnabled(const bool &);

    const Sk8::Audio::eAudioMaterialTypes &Debug_Material() const;

    bool Debug_Material(Sk8::Audio::eAudioMaterialTypes &) const;

    bool Debug_Material(Attrib::TAttrib<enum Sk8::Audio::eAudioMaterialTypes> &) const;

    bool Set_Debug_Material(const Sk8::Audio::eAudioMaterialTypes &);

    // 0x828BF9E0
    const float &ImpactorHardImpactedHard() const
    {
        const TypeOf_ImpactorHardImpactedHard *value = static_cast<const TypeOf_ImpactorHardImpactedHard *>(GetAttributePointer(0x6A2CE33EA5528192ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorHardImpactedHard *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorHardImpactedHard)));
    }

    bool ImpactorHardImpactedHard(float &) const;

    bool ImpactorHardImpactedHard(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorHardImpactedHard(const float &);

    // 0x828BFA40
    const float &ImpactorHardImpactedMedium() const
    {
        const TypeOf_ImpactorHardImpactedMedium *value = static_cast<const TypeOf_ImpactorHardImpactedMedium *>(GetAttributePointer(0x3D28322570ED7FF1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorHardImpactedMedium *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorHardImpactedMedium)));
    }

    bool ImpactorHardImpactedMedium(float &) const;

    bool ImpactorHardImpactedMedium(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorHardImpactedMedium(const float &);

    // 0x828BFAA0
    const float &ImpactorHardImpactedSoft() const
    {
        const TypeOf_ImpactorHardImpactedSoft *value = static_cast<const TypeOf_ImpactorHardImpactedSoft *>(GetAttributePointer(0x5392464132E1ABC7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorHardImpactedSoft *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorHardImpactedSoft)));
    }

    bool ImpactorHardImpactedSoft(float &) const;

    bool ImpactorHardImpactedSoft(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorHardImpactedSoft(const float &);

    // 0x828BFB00
    const float &ImpactorMediumImpactedHard() const
    {
        const TypeOf_ImpactorMediumImpactedHard *value = static_cast<const TypeOf_ImpactorMediumImpactedHard *>(GetAttributePointer(0xFDC01F71E5399DC4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorMediumImpactedHard *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorMediumImpactedHard)));
    }

    bool ImpactorMediumImpactedHard(float &) const;

    bool ImpactorMediumImpactedHard(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorMediumImpactedHard(const float &);

    // 0x828BFB60
    const float &ImpactorMediumImpactedMedium() const
    {
        const TypeOf_ImpactorMediumImpactedMedium *value = static_cast<const TypeOf_ImpactorMediumImpactedMedium *>(GetAttributePointer(0x27BF6478FADD12F3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorMediumImpactedMedium *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorMediumImpactedMedium)));
    }

    bool ImpactorMediumImpactedMedium(float &) const;

    bool ImpactorMediumImpactedMedium(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorMediumImpactedMedium(const float &);

    // 0x828BFBC0
    const float &ImpactorMediumImpactedSoft() const
    {
        const TypeOf_ImpactorMediumImpactedSoft *value = static_cast<const TypeOf_ImpactorMediumImpactedSoft *>(GetAttributePointer(0x286B5B39FD203031ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorMediumImpactedSoft *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorMediumImpactedSoft)));
    }

    bool ImpactorMediumImpactedSoft(float &) const;

    bool ImpactorMediumImpactedSoft(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorMediumImpactedSoft(const float &);

    // 0x828BFC20
    const float &ImpactorSoftImpactedHard() const
    {
        const TypeOf_ImpactorSoftImpactedHard *value = static_cast<const TypeOf_ImpactorSoftImpactedHard *>(GetAttributePointer(0x522047CC06DDFD48ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorSoftImpactedHard *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorSoftImpactedHard)));
    }

    bool ImpactorSoftImpactedHard(float &) const;

    bool ImpactorSoftImpactedHard(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorSoftImpactedHard(const float &);

    // 0x828BFC80
    const float &ImpactorSoftImpactedMedium() const
    {
        const TypeOf_ImpactorSoftImpactedMedium *value = static_cast<const TypeOf_ImpactorSoftImpactedMedium *>(GetAttributePointer(0x90D589943B421F15ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorSoftImpactedMedium *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorSoftImpactedMedium)));
    }

    bool ImpactorSoftImpactedMedium(float &) const;

    bool ImpactorSoftImpactedMedium(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorSoftImpactedMedium(const float &);

    // 0x828BFCE0
    const float &ImpactorSoftImpactedSoft() const
    {
        const TypeOf_ImpactorSoftImpactedSoft *value = static_cast<const TypeOf_ImpactorSoftImpactedSoft *>(GetAttributePointer(0x88E5E36B283DE326ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ImpactorSoftImpactedSoft *>(Attrib::DefaultDataArea(sizeof(TypeOf_ImpactorSoftImpactedSoft)));
    }

    bool ImpactorSoftImpactedSoft(float &) const;

    bool ImpactorSoftImpactedSoft(Attrib::TAttrib<float> &) const;

    bool Set_ImpactorSoftImpactedSoft(const float &);

    // 0x829130F0
    const float &Max_Tumble_Speed_ForSlide() const
    {
        const TypeOf_Max_Tumble_Speed_ForSlide *value = static_cast<const TypeOf_Max_Tumble_Speed_ForSlide *>(GetAttributePointer(0x5D2F244E82CF7255ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Tumble_Speed_ForSlide *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Tumble_Speed_ForSlide)));
    }

    bool Max_Tumble_Speed_ForSlide(float &) const;

    bool Max_Tumble_Speed_ForSlide(Attrib::TAttrib<float> &) const;

    bool Set_Max_Tumble_Speed_ForSlide(const float &);

    // 0x82913150
    const float &MaxForceForBoardL3() const
    {
        const TypeOf_MaxForceForBoardL3 *value = static_cast<const TypeOf_MaxForceForBoardL3 *>(GetAttributePointer(0xFFCED99BBB9EE93Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForBoardL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForBoardL3)));
    }

    bool MaxForceForBoardL3(float &) const;

    bool MaxForceForBoardL3(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForBoardL3(const float &);

    // 0x829131B0
    const float &MaxForceForBoardL4() const
    {
        const TypeOf_MaxForceForBoardL4 *value = static_cast<const TypeOf_MaxForceForBoardL4 *>(GetAttributePointer(0xAD5DF7AC9A395928ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForBoardL4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForBoardL4)));
    }

    bool MaxForceForBoardL4(float &) const;

    bool MaxForceForBoardL4(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForBoardL4(const float &);

    // 0x82913210
    const float &MaxForceForBoneCrackBig() const
    {
        const TypeOf_MaxForceForBoneCrackBig *value = static_cast<const TypeOf_MaxForceForBoneCrackBig *>(GetAttributePointer(0x00960FEDB3EFEE9Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForBoneCrackBig *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForBoneCrackBig)));
    }

    bool MaxForceForBoneCrackBig(float &) const;

    bool MaxForceForBoneCrackBig(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForBoneCrackBig(const float &);

    // 0x82913270
    const float &MaxForceForBoneCrackSmall() const
    {
        const TypeOf_MaxForceForBoneCrackSmall *value = static_cast<const TypeOf_MaxForceForBoneCrackSmall *>(GetAttributePointer(0xFA2AA5A0C0481D00ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForBoneCrackSmall *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForBoneCrackSmall)));
    }

    bool MaxForceForBoneCrackSmall(float &) const;

    bool MaxForceForBoneCrackSmall(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForBoneCrackSmall(const float &);

    // 0x829132D0
    const float &MaxForceForBoneSnap() const
    {
        const TypeOf_MaxForceForBoneSnap *value = static_cast<const TypeOf_MaxForceForBoneSnap *>(GetAttributePointer(0x35FEE8A95523D812ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForBoneSnap *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForBoneSnap)));
    }

    bool MaxForceForBoneSnap(float &) const;

    bool MaxForceForBoneSnap(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForBoneSnap(const float &);

    // 0x82913330
    const float &MaxForceForFaceHitL1() const
    {
        const TypeOf_MaxForceForFaceHitL1 *value = static_cast<const TypeOf_MaxForceForFaceHitL1 *>(GetAttributePointer(0xDF539915EB7E883Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForFaceHitL1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForFaceHitL1)));
    }

    bool MaxForceForFaceHitL1(float &) const;

    bool MaxForceForFaceHitL1(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForFaceHitL1(const float &);

    // 0x82913390
    const float &MaxForceForFaceHitL3() const
    {
        const TypeOf_MaxForceForFaceHitL3 *value = static_cast<const TypeOf_MaxForceForFaceHitL3 *>(GetAttributePointer(0x504D3B73505972D4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForFaceHitL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForFaceHitL3)));
    }

    bool MaxForceForFaceHitL3(float &) const;

    bool MaxForceForFaceHitL3(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForFaceHitL3(const float &);

    // 0x829133F0
    const float &MaxForceForL3() const
    {
        const TypeOf_MaxForceForL3 *value = static_cast<const TypeOf_MaxForceForL3 *>(GetAttributePointer(0x6DF0CCA90AB4485Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForL3)));
    }

    bool MaxForceForL3(float &) const;

    bool MaxForceForL3(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForL3(const float &);

    // 0x82913450
    const float &MaxForceForL4() const
    {
        const TypeOf_MaxForceForL4 *value = static_cast<const TypeOf_MaxForceForL4 *>(GetAttributePointer(0xEDED2A96596E39CAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForL4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForL4)));
    }

    bool MaxForceForL4(float &) const;

    bool MaxForceForL4(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForL4(const float &);

    // 0x829134B0
    const float &MaxForceForTorsoL3() const
    {
        const TypeOf_MaxForceForTorsoL3 *value = static_cast<const TypeOf_MaxForceForTorsoL3 *>(GetAttributePointer(0x7204099258CA99F1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForTorsoL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForTorsoL3)));
    }

    bool MaxForceForTorsoL3(float &) const;

    bool MaxForceForTorsoL3(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForTorsoL3(const float &);

    // 0x82913510
    const float &MaxForceForTorsoL4() const
    {
        const TypeOf_MaxForceForTorsoL4 *value = static_cast<const TypeOf_MaxForceForTorsoL4 *>(GetAttributePointer(0xE449A872806D337Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxForceForTorsoL4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxForceForTorsoL4)));
    }

    bool MaxForceForTorsoL4(float &) const;

    bool MaxForceForTorsoL4(Attrib::TAttrib<float> &) const;

    bool Set_MaxForceForTorsoL4(const float &);

    // 0x82913570
    const float &MinForceForBoardCollision() const
    {
        const TypeOf_MinForceForBoardCollision *value = static_cast<const TypeOf_MinForceForBoardCollision *>(GetAttributePointer(0x006F5A2955BAEF92ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForBoardCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForBoardCollision)));
    }

    bool MinForceForBoardCollision(float &) const;

    bool MinForceForBoardCollision(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForBoardCollision(const float &);

    // 0x829135D0
    const float &MinForceForBoardL3() const
    {
        const TypeOf_MinForceForBoardL3 *value = static_cast<const TypeOf_MinForceForBoardL3 *>(GetAttributePointer(0x1ACF37168F1FB572ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForBoardL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForBoardL3)));
    }

    bool MinForceForBoardL3(float &) const;

    bool MinForceForBoardL3(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForBoardL3(const float &);

    // 0x82913630
    const float &MinForceForBoardL4() const
    {
        const TypeOf_MinForceForBoardL4 *value = static_cast<const TypeOf_MinForceForBoardL4 *>(GetAttributePointer(0xC6418B356234E6ADull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForBoardL4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForBoardL4)));
    }

    bool MinForceForBoardL4(float &) const;

    bool MinForceForBoardL4(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForBoardL4(const float &);

    // 0x82913690
    const float &MinForceForBoneCrackBig() const
    {
        const TypeOf_MinForceForBoneCrackBig *value = static_cast<const TypeOf_MinForceForBoneCrackBig *>(GetAttributePointer(0xAFA4B5090F1BCF36ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForBoneCrackBig *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForBoneCrackBig)));
    }

    bool MinForceForBoneCrackBig(float &) const;

    bool MinForceForBoneCrackBig(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForBoneCrackBig(const float &);

    // 0x829136F0
    const float &MinForceForBoneCrackSmall() const
    {
        const TypeOf_MinForceForBoneCrackSmall *value = static_cast<const TypeOf_MinForceForBoneCrackSmall *>(GetAttributePointer(0xD12003A60E987B9Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForBoneCrackSmall *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForBoneCrackSmall)));
    }

    bool MinForceForBoneCrackSmall(float &) const;

    bool MinForceForBoneCrackSmall(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForBoneCrackSmall(const float &);

    // 0x82913750
    const float &MinForceForBoneSnap() const
    {
        const TypeOf_MinForceForBoneSnap *value = static_cast<const TypeOf_MinForceForBoneSnap *>(GetAttributePointer(0x3695327CFB5E1AC3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForBoneSnap *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForBoneSnap)));
    }

    bool MinForceForBoneSnap(float &) const;

    bool MinForceForBoneSnap(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForBoneSnap(const float &);

    // 0x829137B0
    const float &MinForceForCollision() const
    {
        const TypeOf_MinForceForCollision *value = static_cast<const TypeOf_MinForceForCollision *>(GetAttributePointer(0x36A2C373748B8F3Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForCollision)));
    }

    bool MinForceForCollision(float &) const;

    bool MinForceForCollision(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForCollision(const float &);

    // 0x82913810
    const float &MinForceForFaceHitL1() const
    {
        const TypeOf_MinForceForFaceHitL1 *value = static_cast<const TypeOf_MinForceForFaceHitL1 *>(GetAttributePointer(0x076E9081CA1759E9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForFaceHitL1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForFaceHitL1)));
    }

    bool MinForceForFaceHitL1(float &) const;

    bool MinForceForFaceHitL1(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForFaceHitL1(const float &);

    // 0x82913870
    const float &MinForceForFaceHitL3() const
    {
        const TypeOf_MinForceForFaceHitL3 *value = static_cast<const TypeOf_MinForceForFaceHitL3 *>(GetAttributePointer(0x8E3025BAA686F721ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForFaceHitL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForFaceHitL3)));
    }

    bool MinForceForFaceHitL3(float &) const;

    bool MinForceForFaceHitL3(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForFaceHitL3(const float &);

    // 0x829138D0
    const float &MinForceForL3() const
    {
        const TypeOf_MinForceForL3 *value = static_cast<const TypeOf_MinForceForL3 *>(GetAttributePointer(0x4E89D3D9ED471875ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForL3)));
    }

    bool MinForceForL3(float &) const;

    bool MinForceForL3(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForL3(const float &);

    // 0x82913930
    const float &MinForceForL4() const
    {
        const TypeOf_MinForceForL4 *value = static_cast<const TypeOf_MinForceForL4 *>(GetAttributePointer(0x50C989C31D197EA3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForL4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForL4)));
    }

    bool MinForceForL4(float &) const;

    bool MinForceForL4(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForL4(const float &);

    // 0x82913990
    const float &MinForceForTorsoCollision() const
    {
        const TypeOf_MinForceForTorsoCollision *value = static_cast<const TypeOf_MinForceForTorsoCollision *>(GetAttributePointer(0xB0572681DEC12F7Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForTorsoCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForTorsoCollision)));
    }

    bool MinForceForTorsoCollision(float &) const;

    bool MinForceForTorsoCollision(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForTorsoCollision(const float &);

    // 0x829139F0
    const float &MinForceForTorsoL3() const
    {
        const TypeOf_MinForceForTorsoL3 *value = static_cast<const TypeOf_MinForceForTorsoL3 *>(GetAttributePointer(0x0478E9009A6802B9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForTorsoL3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForTorsoL3)));
    }

    bool MinForceForTorsoL3(float &) const;

    bool MinForceForTorsoL3(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForTorsoL3(const float &);

    // 0x82913A50
    const float &MinForceForTorsoL4() const
    {
        const TypeOf_MinForceForTorsoL4 *value = static_cast<const TypeOf_MinForceForTorsoL4 *>(GetAttributePointer(0xC78BDDDF1CD5C1E6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinForceForTorsoL4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinForceForTorsoL4)));
    }

    bool MinForceForTorsoL4(float &) const;

    bool MinForceForTorsoL4(Attrib::TAttrib<float> &) const;

    bool Set_MinForceForTorsoL4(const float &);

    // 0x82913AB0
    const int &NumFramesOfNoBoardCollision() const
    {
        const TypeOf_NumFramesOfNoBoardCollision *value = static_cast<const TypeOf_NumFramesOfNoBoardCollision *>(GetAttributePointer(0x27D3C5DC3282B59Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NumFramesOfNoBoardCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_NumFramesOfNoBoardCollision)));
    }

    bool NumFramesOfNoBoardCollision(int &) const;

    bool NumFramesOfNoBoardCollision(Attrib::TAttrib<int> &) const;

    bool Set_NumFramesOfNoBoardCollision(const int &);

    // 0x82913B10
    const int &NumFramesOfNoCollision() const
    {
        const TypeOf_NumFramesOfNoCollision *value = static_cast<const TypeOf_NumFramesOfNoCollision *>(GetAttributePointer(0x6DD85F43C1B6E6AAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NumFramesOfNoCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_NumFramesOfNoCollision)));
    }

    bool NumFramesOfNoCollision(int &) const;

    bool NumFramesOfNoCollision(Attrib::TAttrib<int> &) const;

    bool Set_NumFramesOfNoCollision(const int &);

    // 0x82913B70
    const int &NumFramesOfNoTorsoCollision() const
    {
        const TypeOf_NumFramesOfNoTorsoCollision *value = static_cast<const TypeOf_NumFramesOfNoTorsoCollision *>(GetAttributePointer(0x0AF416832809760Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NumFramesOfNoTorsoCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_NumFramesOfNoTorsoCollision)));
    }

    bool NumFramesOfNoTorsoCollision(int &) const;

    bool NumFramesOfNoTorsoCollision(Attrib::TAttrib<int> &) const;

    bool Set_NumFramesOfNoTorsoCollision(const int &);

    // 0x82913BD0
    const bool &PlayBoardCollide() const
    {
        const TypeOf_PlayBoardCollide *value = static_cast<const TypeOf_PlayBoardCollide *>(GetAttributePointer(0xD57939CC595F80E6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PlayBoardCollide *>(Attrib::DefaultDataArea(sizeof(TypeOf_PlayBoardCollide)));
    }

    bool PlayBoardCollide(bool &) const;

    bool PlayBoardCollide(Attrib::TAttrib<bool> &) const;

    bool Set_PlayBoardCollide(const bool &);

    // 0x82913C30
    const bool &PlayBodyCloth() const
    {
        const TypeOf_PlayBodyCloth *value = static_cast<const TypeOf_PlayBodyCloth *>(GetAttributePointer(0x290CEF1F5A452241ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PlayBodyCloth *>(Attrib::DefaultDataArea(sizeof(TypeOf_PlayBodyCloth)));
    }

    bool PlayBodyCloth(bool &) const;

    bool PlayBodyCloth(Attrib::TAttrib<bool> &) const;

    bool Set_PlayBodyCloth(const bool &);

    // 0x82913C90
    const bool &PlayBodyCollide() const
    {
        const TypeOf_PlayBodyCollide *value = static_cast<const TypeOf_PlayBodyCollide *>(GetAttributePointer(0xA3FC4095A2211F9Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PlayBodyCollide *>(Attrib::DefaultDataArea(sizeof(TypeOf_PlayBodyCollide)));
    }

    bool PlayBodyCollide(bool &) const;

    bool PlayBodyCollide(Attrib::TAttrib<bool> &) const;

    bool Set_PlayBodyCollide(const bool &);

    // 0x82913CF0
    const bool &PlayBodySweetners() const
    {
        const TypeOf_PlayBodySweetners *value = static_cast<const TypeOf_PlayBodySweetners *>(GetAttributePointer(0xB90E51F0BD8373FBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PlayBodySweetners *>(Attrib::DefaultDataArea(sizeof(TypeOf_PlayBodySweetners)));
    }

    bool PlayBodySweetners(bool &) const;

    bool PlayBodySweetners(Attrib::TAttrib<bool> &) const;

    bool Set_PlayBodySweetners(const bool &);

    const int &Slide_DecayValue() const;

    bool Slide_DecayValue(int &) const;

    bool Slide_DecayValue(Attrib::TAttrib<int> &) const;

    bool Set_Slide_DecayValue(const int &);

    // 0x82913D50
    const float &Slide_MaxExpectedSpeedPlayer() const
    {
        const TypeOf_Slide_MaxExpectedSpeedPlayer *value = static_cast<const TypeOf_Slide_MaxExpectedSpeedPlayer *>(GetAttributePointer(0x787171ECD02DBBC3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Slide_MaxExpectedSpeedPlayer *>(Attrib::DefaultDataArea(sizeof(TypeOf_Slide_MaxExpectedSpeedPlayer)));
    }

    bool Slide_MaxExpectedSpeedPlayer(float &) const;

    bool Slide_MaxExpectedSpeedPlayer(Attrib::TAttrib<float> &) const;

    bool Set_Slide_MaxExpectedSpeedPlayer(const float &);

    // 0x82913DB0
    const int &Slide_MinSpeedForSlideStart() const
    {
        const TypeOf_Slide_MinSpeedForSlideStart *value = static_cast<const TypeOf_Slide_MinSpeedForSlideStart *>(GetAttributePointer(0xB021DB338B89D0F2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Slide_MinSpeedForSlideStart *>(Attrib::DefaultDataArea(sizeof(TypeOf_Slide_MinSpeedForSlideStart)));
    }

    bool Slide_MinSpeedForSlideStart(int &) const;

    bool Slide_MinSpeedForSlideStart(Attrib::TAttrib<int> &) const;

    bool Set_Slide_MinSpeedForSlideStart(const int &);

    // 0x82913E10
    const int &Slide_MinSpeedForSlideStop() const
    {
        const TypeOf_Slide_MinSpeedForSlideStop *value = static_cast<const TypeOf_Slide_MinSpeedForSlideStop *>(GetAttributePointer(0x746EA8EF187E1571ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Slide_MinSpeedForSlideStop *>(Attrib::DefaultDataArea(sizeof(TypeOf_Slide_MinSpeedForSlideStop)));
    }

    bool Slide_MinSpeedForSlideStop(int &) const;

    bool Slide_MinSpeedForSlideStop(Attrib::TAttrib<int> &) const;

    bool Set_Slide_MinSpeedForSlideStop(const int &);

    const float &Slide_NumFramesDelayStart() const;

    bool Slide_NumFramesDelayStart(float &) const;

    bool Slide_NumFramesDelayStart(Attrib::TAttrib<float> &) const;

    bool Set_Slide_NumFramesDelayStart(const float &);

    // 0x82913E70
    const int &Slide_TimeIncrement() const
    {
        const TypeOf_Slide_TimeIncrement *value = static_cast<const TypeOf_Slide_TimeIncrement *>(GetAttributePointer(0x4435464D195C3526ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Slide_TimeIncrement *>(Attrib::DefaultDataArea(sizeof(TypeOf_Slide_TimeIncrement)));
    }

    bool Slide_TimeIncrement(int &) const;

    bool Slide_TimeIncrement(Attrib::TAttrib<int> &) const;

    bool Set_Slide_TimeIncrement(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_collisions &ConvertFromInstance(const Attrib::Instance &);

    static aud_collisions &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_COLLISIONS_H
