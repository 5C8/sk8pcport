// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_reverb: generated accessors for the "aud_reverb" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_REVERB_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_REVERB_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Reverb settings of one environment (ID): input gain and notch filter, the sends to the two
/// delays and the reverb, each delay's time, feedback, gain, filters, LFO and pan, and the reverb's
/// pre-delay, model 1 parameters and output channel gains and filters; read by
/// Sk8::Audio::SFXObj_Reverb (InitSFX, SetupWPVerb, VerbInit, VerbUpdate, GetReverbID,
/// GetReverbCategory).
class aud_reverb : private Attrib::Instance
{
    typedef float TypeOf_Delay_0_Delay_Feedback;
    typedef float TypeOf_Delay_0_Delay_Time;
    typedef float TypeOf_Delay_0_Gain;
    typedef float TypeOf_Delay_0_HPF_Frequency;
    typedef float TypeOf_Delay_0_LFO_Depth;
    typedef float TypeOf_Delay_0_LFO_Frequency;
    typedef float TypeOf_Delay_0_LPF_Frequency;
    typedef float TypeOf_Delay_0_Pan_Azimuth;
    typedef float TypeOf_Delay_0_Pan_Level;
    typedef float TypeOf_Delay_0_Pan_Radius;
    typedef float TypeOf_Delay_1_Delay_Feedback;
    typedef float TypeOf_Delay_1_Delay_Time;
    typedef float TypeOf_Delay_1_Gain;
    typedef float TypeOf_Delay_1_HPF_Frequency;
    typedef float TypeOf_Delay_1_LFO_Depth;
    typedef float TypeOf_Delay_1_LFO_Frequency;
    typedef float TypeOf_Delay_1_LPF_Frequency;
    typedef float TypeOf_Delay_1_Pan_Azimuth;
    typedef float TypeOf_Delay_1_Pan_Level;
    typedef float TypeOf_Delay_1_Pan_Radius;
    typedef float TypeOf_Delay_Pan_LFO_Depth;
    typedef float TypeOf_Delay_Pan_LFO_Frequency;
    typedef float TypeOf_Env_Gain_In;
    typedef float TypeOf_Env_Notch_Frequency;
    typedef float TypeOf_Env_Notch_Gain;
    typedef float TypeOf_Env_Notch_LFO_Depth;
    typedef float TypeOf_Env_Notch_LFO_Frequency;
    typedef float TypeOf_Env_Notch_Q;
    typedef float TypeOf_Env_Send_Delay_0;
    typedef float TypeOf_Env_Send_Delay_1;
    typedef float TypeOf_Env_Send_Reverb;
    typedef int TypeOf_ID;
    typedef float TypeOf_Reverb_Left_Gain;
    typedef float TypeOf_Reverb_Left_HPF_Frequency;
    typedef float TypeOf_Reverb_Left_LPF_Frequency;
    typedef float TypeOf_Reverb_Model1_Brightness;
    typedef float TypeOf_Reverb_Model1_OutGain;
    typedef float TypeOf_Reverb_Model1_Size;
    typedef float TypeOf_Reverb_Model1_Time;
    typedef float TypeOf_Reverb_PreDelay_FeedBack;
    typedef float TypeOf_Reverb_PreDelay_Time;
    typedef float TypeOf_Reverb_Right_Gain;
    typedef float TypeOf_Reverb_Right_HPF_Frequency;
    typedef float TypeOf_Reverb_Right_LPF_Frequency;
    typedef float TypeOf_SendEnv_0;
    typedef float TypeOf_SendEnv_1;

public:
    // 0x82920468
    static unsigned __int64 ClassKey()
    {
        return 0x204CAC1FD77088B8ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x829284F8
    aud_reverb(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_reverb(const Attrib::RefSpec &, unsigned int);

    aud_reverb(const Attrib::Instance &);

    // 0x829203D0
    aud_reverb(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x82920410
    ~aud_reverb()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82920420
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82920418
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x82920428
    const aud_reverb &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82928570
    const aud_reverb &operator=(const aud_reverb &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_reverb &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_reverb &) const;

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

    // 0x82920488
    const float &Delay_0_Delay_Feedback() const
    {
        const TypeOf_Delay_0_Delay_Feedback *value = static_cast<const TypeOf_Delay_0_Delay_Feedback *>(GetAttributePointer(0xEECADFA12642D9F3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_0_Delay_Feedback *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_0_Delay_Feedback)));
    }

    bool Delay_0_Delay_Feedback(float &) const;

    bool Delay_0_Delay_Feedback(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_Delay_Feedback(const float &);

    // 0x829204E8
    const float &Delay_0_Delay_Time() const
    {
        const TypeOf_Delay_0_Delay_Time *value = static_cast<const TypeOf_Delay_0_Delay_Time *>(GetAttributePointer(0xB388DAFB738410FCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_0_Delay_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_0_Delay_Time)));
    }

    bool Delay_0_Delay_Time(float &) const;

    bool Delay_0_Delay_Time(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_Delay_Time(const float &);

    // 0x82920548
    const float &Delay_0_Gain() const
    {
        const TypeOf_Delay_0_Gain *value = static_cast<const TypeOf_Delay_0_Gain *>(GetAttributePointer(0x796D8327E0995ECCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_0_Gain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_0_Gain)));
    }

    bool Delay_0_Gain(float &) const;

    bool Delay_0_Gain(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_Gain(const float &);

    // 0x829205A8
    const float &Delay_0_HPF_Frequency() const
    {
        const TypeOf_Delay_0_HPF_Frequency *value = static_cast<const TypeOf_Delay_0_HPF_Frequency *>(GetAttributePointer(0xD6812FA712AACD13ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_0_HPF_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_0_HPF_Frequency)));
    }

    bool Delay_0_HPF_Frequency(float &) const;

    bool Delay_0_HPF_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_HPF_Frequency(const float &);

    // 0x82920608
    const float &Delay_0_LFO_Depth() const
    {
        const TypeOf_Delay_0_LFO_Depth *value = static_cast<const TypeOf_Delay_0_LFO_Depth *>(GetAttributePointer(0x7B2416B80E3BA149ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_0_LFO_Depth *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_0_LFO_Depth)));
    }

    bool Delay_0_LFO_Depth(float &) const;

    bool Delay_0_LFO_Depth(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_LFO_Depth(const float &);

    // 0x82920668
    const float &Delay_0_LFO_Frequency() const
    {
        const TypeOf_Delay_0_LFO_Frequency *value = static_cast<const TypeOf_Delay_0_LFO_Frequency *>(GetAttributePointer(0x843273C75A0984F5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_0_LFO_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_0_LFO_Frequency)));
    }

    bool Delay_0_LFO_Frequency(float &) const;

    bool Delay_0_LFO_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_LFO_Frequency(const float &);

    // 0x829206C8
    const float &Delay_0_LPF_Frequency() const
    {
        const TypeOf_Delay_0_LPF_Frequency *value = static_cast<const TypeOf_Delay_0_LPF_Frequency *>(GetAttributePointer(0x7492F9438252B839ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_0_LPF_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_0_LPF_Frequency)));
    }

    bool Delay_0_LPF_Frequency(float &) const;

    bool Delay_0_LPF_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_LPF_Frequency(const float &);

    const float &Delay_0_Pan_Azimuth() const;

    bool Delay_0_Pan_Azimuth(float &) const;

    bool Delay_0_Pan_Azimuth(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_Pan_Azimuth(const float &);

    const float &Delay_0_Pan_Level() const;

    bool Delay_0_Pan_Level(float &) const;

    bool Delay_0_Pan_Level(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_Pan_Level(const float &);

    const float &Delay_0_Pan_Radius() const;

    bool Delay_0_Pan_Radius(float &) const;

    bool Delay_0_Pan_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Delay_0_Pan_Radius(const float &);

    // 0x82920728
    const float &Delay_1_Delay_Feedback() const
    {
        const TypeOf_Delay_1_Delay_Feedback *value = static_cast<const TypeOf_Delay_1_Delay_Feedback *>(GetAttributePointer(0xFC50736430148B30ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_1_Delay_Feedback *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_1_Delay_Feedback)));
    }

    bool Delay_1_Delay_Feedback(float &) const;

    bool Delay_1_Delay_Feedback(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_Delay_Feedback(const float &);

    // 0x82920788
    const float &Delay_1_Delay_Time() const
    {
        const TypeOf_Delay_1_Delay_Time *value = static_cast<const TypeOf_Delay_1_Delay_Time *>(GetAttributePointer(0x433B43350289C6CEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_1_Delay_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_1_Delay_Time)));
    }

    bool Delay_1_Delay_Time(float &) const;

    bool Delay_1_Delay_Time(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_Delay_Time(const float &);

    // 0x829207E8
    const float &Delay_1_Gain() const
    {
        const TypeOf_Delay_1_Gain *value = static_cast<const TypeOf_Delay_1_Gain *>(GetAttributePointer(0x81504B05719020A0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_1_Gain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_1_Gain)));
    }

    bool Delay_1_Gain(float &) const;

    bool Delay_1_Gain(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_Gain(const float &);

    // 0x82920848
    const float &Delay_1_HPF_Frequency() const
    {
        const TypeOf_Delay_1_HPF_Frequency *value = static_cast<const TypeOf_Delay_1_HPF_Frequency *>(GetAttributePointer(0xE9E26ECCA2D28D11ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_1_HPF_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_1_HPF_Frequency)));
    }

    bool Delay_1_HPF_Frequency(float &) const;

    bool Delay_1_HPF_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_HPF_Frequency(const float &);

    // 0x829208A8
    const float &Delay_1_LFO_Depth() const
    {
        const TypeOf_Delay_1_LFO_Depth *value = static_cast<const TypeOf_Delay_1_LFO_Depth *>(GetAttributePointer(0x024737095437438Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_1_LFO_Depth *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_1_LFO_Depth)));
    }

    bool Delay_1_LFO_Depth(float &) const;

    bool Delay_1_LFO_Depth(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_LFO_Depth(const float &);

    // 0x82920908
    const float &Delay_1_LFO_Frequency() const
    {
        const TypeOf_Delay_1_LFO_Frequency *value = static_cast<const TypeOf_Delay_1_LFO_Frequency *>(GetAttributePointer(0xEDA35434B3617A0Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_1_LFO_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_1_LFO_Frequency)));
    }

    bool Delay_1_LFO_Frequency(float &) const;

    bool Delay_1_LFO_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_LFO_Frequency(const float &);

    // 0x82920968
    const float &Delay_1_LPF_Frequency() const
    {
        const TypeOf_Delay_1_LPF_Frequency *value = static_cast<const TypeOf_Delay_1_LPF_Frequency *>(GetAttributePointer(0x3E80A0539763F3DFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_1_LPF_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_1_LPF_Frequency)));
    }

    bool Delay_1_LPF_Frequency(float &) const;

    bool Delay_1_LPF_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_LPF_Frequency(const float &);

    const float &Delay_1_Pan_Azimuth() const;

    bool Delay_1_Pan_Azimuth(float &) const;

    bool Delay_1_Pan_Azimuth(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_Pan_Azimuth(const float &);

    const float &Delay_1_Pan_Level() const;

    bool Delay_1_Pan_Level(float &) const;

    bool Delay_1_Pan_Level(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_Pan_Level(const float &);

    const float &Delay_1_Pan_Radius() const;

    bool Delay_1_Pan_Radius(float &) const;

    bool Delay_1_Pan_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Delay_1_Pan_Radius(const float &);

    // 0x829209C8
    const float &Delay_Pan_LFO_Depth() const
    {
        const TypeOf_Delay_Pan_LFO_Depth *value = static_cast<const TypeOf_Delay_Pan_LFO_Depth *>(GetAttributePointer(0x30DCBFB636929C6Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_Pan_LFO_Depth *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_Pan_LFO_Depth)));
    }

    bool Delay_Pan_LFO_Depth(float &) const;

    bool Delay_Pan_LFO_Depth(Attrib::TAttrib<float> &) const;

    bool Set_Delay_Pan_LFO_Depth(const float &);

    // 0x82920A28
    const float &Delay_Pan_LFO_Frequency() const
    {
        const TypeOf_Delay_Pan_LFO_Frequency *value = static_cast<const TypeOf_Delay_Pan_LFO_Frequency *>(GetAttributePointer(0x27D28928F58346B1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Delay_Pan_LFO_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Delay_Pan_LFO_Frequency)));
    }

    bool Delay_Pan_LFO_Frequency(float &) const;

    bool Delay_Pan_LFO_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Delay_Pan_LFO_Frequency(const float &);

    // 0x82920A88
    const float &Env_Gain_In() const
    {
        const TypeOf_Env_Gain_In *value = static_cast<const TypeOf_Env_Gain_In *>(GetAttributePointer(0xC76E3B36EC05F9E0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Gain_In *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Gain_In)));
    }

    bool Env_Gain_In(float &) const;

    bool Env_Gain_In(Attrib::TAttrib<float> &) const;

    bool Set_Env_Gain_In(const float &);

    // 0x82920AE8
    const float &Env_Notch_Frequency() const
    {
        const TypeOf_Env_Notch_Frequency *value = static_cast<const TypeOf_Env_Notch_Frequency *>(GetAttributePointer(0x2DA3FDBA90F64924ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Notch_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Notch_Frequency)));
    }

    bool Env_Notch_Frequency(float &) const;

    bool Env_Notch_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Env_Notch_Frequency(const float &);

    // 0x82920B48
    const float &Env_Notch_Gain() const
    {
        const TypeOf_Env_Notch_Gain *value = static_cast<const TypeOf_Env_Notch_Gain *>(GetAttributePointer(0xDECBDDB58AC61519ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Notch_Gain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Notch_Gain)));
    }

    bool Env_Notch_Gain(float &) const;

    bool Env_Notch_Gain(Attrib::TAttrib<float> &) const;

    bool Set_Env_Notch_Gain(const float &);

    // 0x82920BA8
    const float &Env_Notch_LFO_Depth() const
    {
        const TypeOf_Env_Notch_LFO_Depth *value = static_cast<const TypeOf_Env_Notch_LFO_Depth *>(GetAttributePointer(0x8249454FFE32EA2Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Notch_LFO_Depth *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Notch_LFO_Depth)));
    }

    bool Env_Notch_LFO_Depth(float &) const;

    bool Env_Notch_LFO_Depth(Attrib::TAttrib<float> &) const;

    bool Set_Env_Notch_LFO_Depth(const float &);

    // 0x82920C08
    const float &Env_Notch_LFO_Frequency() const
    {
        const TypeOf_Env_Notch_LFO_Frequency *value = static_cast<const TypeOf_Env_Notch_LFO_Frequency *>(GetAttributePointer(0x533ED00D3783EF02ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Notch_LFO_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Notch_LFO_Frequency)));
    }

    bool Env_Notch_LFO_Frequency(float &) const;

    bool Env_Notch_LFO_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Env_Notch_LFO_Frequency(const float &);

    // 0x82920C68
    const float &Env_Notch_Q() const
    {
        const TypeOf_Env_Notch_Q *value = static_cast<const TypeOf_Env_Notch_Q *>(GetAttributePointer(0x2EBE3CBF5E339625ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Notch_Q *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Notch_Q)));
    }

    bool Env_Notch_Q(float &) const;

    bool Env_Notch_Q(Attrib::TAttrib<float> &) const;

    bool Set_Env_Notch_Q(const float &);

    // 0x82920CC8
    const float &Env_Send_Delay_0() const
    {
        const TypeOf_Env_Send_Delay_0 *value = static_cast<const TypeOf_Env_Send_Delay_0 *>(GetAttributePointer(0xB3BB9F5129BBCFB5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Send_Delay_0 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Send_Delay_0)));
    }

    bool Env_Send_Delay_0(float &) const;

    bool Env_Send_Delay_0(Attrib::TAttrib<float> &) const;

    bool Set_Env_Send_Delay_0(const float &);

    // 0x82920D28
    const float &Env_Send_Delay_1() const
    {
        const TypeOf_Env_Send_Delay_1 *value = static_cast<const TypeOf_Env_Send_Delay_1 *>(GetAttributePointer(0xC8A4239F7CBBF072ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Send_Delay_1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Send_Delay_1)));
    }

    bool Env_Send_Delay_1(float &) const;

    bool Env_Send_Delay_1(Attrib::TAttrib<float> &) const;

    bool Set_Env_Send_Delay_1(const float &);

    // 0x82920D88
    const float &Env_Send_Reverb() const
    {
        const TypeOf_Env_Send_Reverb *value = static_cast<const TypeOf_Env_Send_Reverb *>(GetAttributePointer(0x578AB8D6BF494236ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Env_Send_Reverb *>(Attrib::DefaultDataArea(sizeof(TypeOf_Env_Send_Reverb)));
    }

    bool Env_Send_Reverb(float &) const;

    bool Env_Send_Reverb(Attrib::TAttrib<float> &) const;

    bool Set_Env_Send_Reverb(const float &);

    // 0x82920DE8
    const int &ID() const
    {
        const TypeOf_ID *value = static_cast<const TypeOf_ID *>(GetAttributePointer(0x3F9A78465CFFC183ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ID *>(Attrib::DefaultDataArea(sizeof(TypeOf_ID)));
    }

    bool ID(int &) const;

    bool ID(Attrib::TAttrib<int> &) const;

    bool Set_ID(const int &);

    // 0x82920E48
    const float &Reverb_Left_Gain() const
    {
        const TypeOf_Reverb_Left_Gain *value = static_cast<const TypeOf_Reverb_Left_Gain *>(GetAttributePointer(0x4ABF29854AA8167Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Left_Gain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Left_Gain)));
    }

    bool Reverb_Left_Gain(float &) const;

    bool Reverb_Left_Gain(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Left_Gain(const float &);

    // 0x82920EA8
    const float &Reverb_Left_HPF_Frequency() const
    {
        const TypeOf_Reverb_Left_HPF_Frequency *value = static_cast<const TypeOf_Reverb_Left_HPF_Frequency *>(GetAttributePointer(0x4C50D4334042E446ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Left_HPF_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Left_HPF_Frequency)));
    }

    bool Reverb_Left_HPF_Frequency(float &) const;

    bool Reverb_Left_HPF_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Left_HPF_Frequency(const float &);

    // 0x82920F08
    const float &Reverb_Left_LPF_Frequency() const
    {
        const TypeOf_Reverb_Left_LPF_Frequency *value = static_cast<const TypeOf_Reverb_Left_LPF_Frequency *>(GetAttributePointer(0xD548E99383500988ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Left_LPF_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Left_LPF_Frequency)));
    }

    bool Reverb_Left_LPF_Frequency(float &) const;

    bool Reverb_Left_LPF_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Left_LPF_Frequency(const float &);

    // 0x82920F68
    const float &Reverb_Model1_Brightness() const
    {
        const TypeOf_Reverb_Model1_Brightness *value = static_cast<const TypeOf_Reverb_Model1_Brightness *>(GetAttributePointer(0x1812369BC788F71Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Model1_Brightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Model1_Brightness)));
    }

    bool Reverb_Model1_Brightness(float &) const;

    bool Reverb_Model1_Brightness(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Model1_Brightness(const float &);

    // 0x82920FC8
    const float &Reverb_Model1_OutGain() const
    {
        const TypeOf_Reverb_Model1_OutGain *value = static_cast<const TypeOf_Reverb_Model1_OutGain *>(GetAttributePointer(0x5075CFC3C70ACB30ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Model1_OutGain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Model1_OutGain)));
    }

    bool Reverb_Model1_OutGain(float &) const;

    bool Reverb_Model1_OutGain(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Model1_OutGain(const float &);

    // 0x82921028
    const float &Reverb_Model1_Size() const
    {
        const TypeOf_Reverb_Model1_Size *value = static_cast<const TypeOf_Reverb_Model1_Size *>(GetAttributePointer(0x2490987C531FB4E9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Model1_Size *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Model1_Size)));
    }

    bool Reverb_Model1_Size(float &) const;

    bool Reverb_Model1_Size(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Model1_Size(const float &);

    // 0x82921088
    const float &Reverb_Model1_Time() const
    {
        const TypeOf_Reverb_Model1_Time *value = static_cast<const TypeOf_Reverb_Model1_Time *>(GetAttributePointer(0xFA81EA055905EB17ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Model1_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Model1_Time)));
    }

    bool Reverb_Model1_Time(float &) const;

    bool Reverb_Model1_Time(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Model1_Time(const float &);

    // 0x829210E8
    const float &Reverb_PreDelay_FeedBack() const
    {
        const TypeOf_Reverb_PreDelay_FeedBack *value = static_cast<const TypeOf_Reverb_PreDelay_FeedBack *>(GetAttributePointer(0x8968075E7CBACC4Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_PreDelay_FeedBack *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_PreDelay_FeedBack)));
    }

    bool Reverb_PreDelay_FeedBack(float &) const;

    bool Reverb_PreDelay_FeedBack(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_PreDelay_FeedBack(const float &);

    // 0x82921148
    const float &Reverb_PreDelay_Time() const
    {
        const TypeOf_Reverb_PreDelay_Time *value = static_cast<const TypeOf_Reverb_PreDelay_Time *>(GetAttributePointer(0x66588E403F254F64ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_PreDelay_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_PreDelay_Time)));
    }

    bool Reverb_PreDelay_Time(float &) const;

    bool Reverb_PreDelay_Time(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_PreDelay_Time(const float &);

    // 0x829211A8
    const float &Reverb_Right_Gain() const
    {
        const TypeOf_Reverb_Right_Gain *value = static_cast<const TypeOf_Reverb_Right_Gain *>(GetAttributePointer(0x22FB428A30D3602Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Right_Gain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Right_Gain)));
    }

    bool Reverb_Right_Gain(float &) const;

    bool Reverb_Right_Gain(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Right_Gain(const float &);

    // 0x82921208
    const float &Reverb_Right_HPF_Frequency() const
    {
        const TypeOf_Reverb_Right_HPF_Frequency *value = static_cast<const TypeOf_Reverb_Right_HPF_Frequency *>(GetAttributePointer(0x4E7CDD2F6C41296Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Right_HPF_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Right_HPF_Frequency)));
    }

    bool Reverb_Right_HPF_Frequency(float &) const;

    bool Reverb_Right_HPF_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Right_HPF_Frequency(const float &);

    // 0x82921268
    const float &Reverb_Right_LPF_Frequency() const
    {
        const TypeOf_Reverb_Right_LPF_Frequency *value = static_cast<const TypeOf_Reverb_Right_LPF_Frequency *>(GetAttributePointer(0x48376C6D695CDDBBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Reverb_Right_LPF_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Reverb_Right_LPF_Frequency)));
    }

    bool Reverb_Right_LPF_Frequency(float &) const;

    bool Reverb_Right_LPF_Frequency(Attrib::TAttrib<float> &) const;

    bool Set_Reverb_Right_LPF_Frequency(const float &);

    const float &SendEnv_0() const;

    bool SendEnv_0(float &) const;

    bool SendEnv_0(Attrib::TAttrib<float> &) const;

    bool Set_SendEnv_0(const float &);

    const float &SendEnv_1() const;

    bool SendEnv_1(float &) const;

    bool SendEnv_1(Attrib::TAttrib<float> &) const;

    bool Set_SendEnv_1(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_reverb &ConvertFromInstance(const Attrib::Instance &);

    static aud_reverb &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_REVERB_H
