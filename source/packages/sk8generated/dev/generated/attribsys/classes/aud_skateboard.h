// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_skateboard: generated accessors for the "aud_skateboard" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_SKATEBOARD_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_SKATEBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/sndutils.h"
#include "ext-include/maths/matrix.h"
#include "grainplayer/audboard.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of the skateboard's rolling sounds, per surface
/// (Sk8::Audio::SFXObj_SkateBoard::LoadDataForSurface): carve frequency shift and turn intensity,
/// foot braking slope and grain parameters, g-force frequency shift, slow-down and volume, bowl and
/// hill compression, manual volume and frequency shift, push envelope (attack, decay, sustain,
/// factor, frequency shift, maximum speed), rattle and maximum speed, the speed ramp, squeaks, the
/// pre-land whoosh and debug surface and wheel tests; created by SFXObj_SkateBoard and
/// Sk8::GlobalAttributeCollection (aud_skateboard_default), read by SFXObj_SkateBoard.
class aud_skateboard : private Attrib::Instance
{
    typedef float TypeOf_Carve_FrequencyShift;
    typedef float TypeOf_Carve_MaxChange_Into;
    typedef float TypeOf_Carve_MaxChange_Out;
    typedef float TypeOf_Carve_MaxTurn;
    typedef int TypeOf_Debug_PowerSlideTestSurface;
    typedef Sk8::Audio::Utils::SlopeParams TypeOf_FootBreakingParams;
    typedef float TypeOf_GForce_Frequency_Shift;
    typedef float TypeOf_GForce_Frequency_Shift_NoLoad;
    typedef float TypeOf_GForce_Slow_Down_Velocity;
    typedef float TypeOf_GForce_Volume_Mult;
    typedef const char *TypeOf_GrainFile;
    typedef AudBoard::GrainParams TypeOf_GrainParams;
    typedef float TypeOf_Manual_FequencyShift;
    typedef float TypeOf_Manual_Volume;
    typedef float TypeOf_Max_Bowl_Compression;
    typedef float TypeOf_Max_Hill_Compression;
    typedef float TypeOf_MaxSpeed;
    typedef bool TypeOf_PreLand_Whoosh_Enabled;
    typedef int TypeOf_Push_Attack;
    typedef int TypeOf_Push_Decay;
    typedef float TypeOf_Push_Factor;
    typedef float TypeOf_Push_Factor_At_Max;
    typedef int TypeOf_Push_Frequency_Attack;
    typedef int TypeOf_Push_Frequency_Decay;
    typedef float TypeOf_Push_Frequency_Shift;
    typedef float TypeOf_Push_Frequency_Shift_At_Max;
    typedef int TypeOf_Push_Frequency_Sustain;
    typedef float TypeOf_Push_Max_Speed;
    typedef int TypeOf_Push_Sustain;
    typedef float TypeOf_Rattle_MaxSpeed;
    typedef Attrib::Types::Matrix TypeOf_Speed_Ramp;
    typedef bool TypeOf_Squeak_Enabled;
    typedef float TypeOf_Squeak_Max_Angular_Vel;
    typedef int TypeOf_Squeak_Min_Angle;
    typedef int TypeOf_Squeak_Vol;
    typedef int TypeOf_Surface_Test;
    typedef int TypeOf_Wheels_Test;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Attrib::Types::Matrix Speed_Ramp;
        float MaxSpeed;
    };

    // 0x829168D8
    static unsigned __int64 ClassKey()
    {
        return 0x7AB23C11B6ADA2DEull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AB990
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_skateboard");
    }

    static void operator delete(void *, void *);

    // 0x830ABA08
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_skateboard");
    }

    // 0x830ABA88
    aud_skateboard(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    aud_skateboard(const Attrib::RefSpec &, unsigned int);

    aud_skateboard(const Attrib::Instance &);

    // 0x82916868
    aud_skateboard(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x829168C8
    ~aud_skateboard()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82926018
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x829168D0
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_skateboard &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_skateboard &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_skateboard &) const;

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

    // 0x829168F8
    const float &Carve_FrequencyShift() const
    {
        const TypeOf_Carve_FrequencyShift *value = static_cast<const TypeOf_Carve_FrequencyShift *>(GetAttributePointer(0x145D8340A9440DA3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Carve_FrequencyShift *>(Attrib::DefaultDataArea(sizeof(TypeOf_Carve_FrequencyShift)));
    }

    bool Carve_FrequencyShift(float &) const;

    bool Carve_FrequencyShift(Attrib::TAttrib<float> &) const;

    bool Set_Carve_FrequencyShift(const float &);

    // 0x82916958
    const float &Carve_MaxChange_Into() const
    {
        const TypeOf_Carve_MaxChange_Into *value = static_cast<const TypeOf_Carve_MaxChange_Into *>(GetAttributePointer(0x281FF01081475899ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Carve_MaxChange_Into *>(Attrib::DefaultDataArea(sizeof(TypeOf_Carve_MaxChange_Into)));
    }

    bool Carve_MaxChange_Into(float &) const;

    bool Carve_MaxChange_Into(Attrib::TAttrib<float> &) const;

    bool Set_Carve_MaxChange_Into(const float &);

    // 0x829169B8
    const float &Carve_MaxChange_Out() const
    {
        const TypeOf_Carve_MaxChange_Out *value = static_cast<const TypeOf_Carve_MaxChange_Out *>(GetAttributePointer(0x63764B8C7EB9EC9Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Carve_MaxChange_Out *>(Attrib::DefaultDataArea(sizeof(TypeOf_Carve_MaxChange_Out)));
    }

    bool Carve_MaxChange_Out(float &) const;

    bool Carve_MaxChange_Out(Attrib::TAttrib<float> &) const;

    bool Set_Carve_MaxChange_Out(const float &);

    // 0x82916A18
    const float &Carve_MaxTurn() const
    {
        const TypeOf_Carve_MaxTurn *value = static_cast<const TypeOf_Carve_MaxTurn *>(GetAttributePointer(0x5C9AA28695C17004ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Carve_MaxTurn *>(Attrib::DefaultDataArea(sizeof(TypeOf_Carve_MaxTurn)));
    }

    bool Carve_MaxTurn(float &) const;

    bool Carve_MaxTurn(Attrib::TAttrib<float> &) const;

    bool Set_Carve_MaxTurn(const float &);

    const int &Debug_PowerSlideTestSurface() const;

    bool Debug_PowerSlideTestSurface(int &) const;

    bool Debug_PowerSlideTestSurface(Attrib::TAttrib<int> &) const;

    bool Set_Debug_PowerSlideTestSurface(const int &);

    // 0x82916A78
    const Sk8::Audio::Utils::SlopeParams &FootBreakingParams() const
    {
        const TypeOf_FootBreakingParams *value = static_cast<const TypeOf_FootBreakingParams *>(GetAttributePointer(0x7473E140345A1A57ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FootBreakingParams *>(Attrib::DefaultDataArea(sizeof(TypeOf_FootBreakingParams)));
    }

    bool FootBreakingParams(Sk8::Audio::Utils::SlopeParams &) const;

    bool FootBreakingParams(Attrib::TAttrib<Sk8::Audio::Utils::SlopeParams> &) const;

    bool Set_FootBreakingParams(const Sk8::Audio::Utils::SlopeParams &);

    // 0x82916AD8
    const float &GForce_Frequency_Shift() const
    {
        const TypeOf_GForce_Frequency_Shift *value = static_cast<const TypeOf_GForce_Frequency_Shift *>(GetAttributePointer(0x1F459FC797B2C6BAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GForce_Frequency_Shift *>(Attrib::DefaultDataArea(sizeof(TypeOf_GForce_Frequency_Shift)));
    }

    bool GForce_Frequency_Shift(float &) const;

    bool GForce_Frequency_Shift(Attrib::TAttrib<float> &) const;

    bool Set_GForce_Frequency_Shift(const float &);

    // 0x82916B38
    const float &GForce_Frequency_Shift_NoLoad() const
    {
        const TypeOf_GForce_Frequency_Shift_NoLoad *value = static_cast<const TypeOf_GForce_Frequency_Shift_NoLoad *>(GetAttributePointer(0x7FFF3A8AD44809EFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GForce_Frequency_Shift_NoLoad *>(Attrib::DefaultDataArea(sizeof(TypeOf_GForce_Frequency_Shift_NoLoad)));
    }

    bool GForce_Frequency_Shift_NoLoad(float &) const;

    bool GForce_Frequency_Shift_NoLoad(Attrib::TAttrib<float> &) const;

    bool Set_GForce_Frequency_Shift_NoLoad(const float &);

    // 0x82916B98
    const float &GForce_Slow_Down_Velocity() const
    {
        const TypeOf_GForce_Slow_Down_Velocity *value = static_cast<const TypeOf_GForce_Slow_Down_Velocity *>(GetAttributePointer(0xD380D303C64CF6F8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GForce_Slow_Down_Velocity *>(Attrib::DefaultDataArea(sizeof(TypeOf_GForce_Slow_Down_Velocity)));
    }

    bool GForce_Slow_Down_Velocity(float &) const;

    bool GForce_Slow_Down_Velocity(Attrib::TAttrib<float> &) const;

    bool Set_GForce_Slow_Down_Velocity(const float &);

    // 0x82916BF8
    const float &GForce_Volume_Mult() const
    {
        const TypeOf_GForce_Volume_Mult *value = static_cast<const TypeOf_GForce_Volume_Mult *>(GetAttributePointer(0xCEC749561306022Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GForce_Volume_Mult *>(Attrib::DefaultDataArea(sizeof(TypeOf_GForce_Volume_Mult)));
    }

    bool GForce_Volume_Mult(float &) const;

    bool GForce_Volume_Mult(Attrib::TAttrib<float> &) const;

    bool Set_GForce_Volume_Mult(const float &);

    // 0x82916C58
    const char *const &GrainFile() const
    {
        const TypeOf_GrainFile *value = static_cast<const TypeOf_GrainFile *>(GetAttributePointer(0x2C073BF8BC45063Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile)));
    }

    bool GrainFile(const char *&) const;

    bool GrainFile(Attrib::TAttrib<char const *> &) const;

    bool Set_GrainFile(const char *const &);

    // 0x82916CB8
    const AudBoard::GrainParams &GrainParams(unsigned int index) const
    {
        const TypeOf_GrainParams *value = static_cast<const TypeOf_GrainParams *>(GetAttributePointer(0xD18D1174735E5CDEull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainParams *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainParams)));
    }

    bool GrainParams(AudBoard::GrainParams &, unsigned int) const;

    bool GrainParams(Attrib::TAttrib<AudBoard::GrainParams> &) const;

    unsigned int Num_GrainParams() const;

    bool Set_GrainParams(const AudBoard::GrainParams &, unsigned int);

    // 0x82916D18
    const float &Manual_FequencyShift() const
    {
        const TypeOf_Manual_FequencyShift *value = static_cast<const TypeOf_Manual_FequencyShift *>(GetAttributePointer(0xF62BC5EBD8E5DDE8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Manual_FequencyShift *>(Attrib::DefaultDataArea(sizeof(TypeOf_Manual_FequencyShift)));
    }

    bool Manual_FequencyShift(float &) const;

    bool Manual_FequencyShift(Attrib::TAttrib<float> &) const;

    bool Set_Manual_FequencyShift(const float &);

    // 0x82916D78
    const float &Manual_Volume() const
    {
        const TypeOf_Manual_Volume *value = static_cast<const TypeOf_Manual_Volume *>(GetAttributePointer(0x6BDC44AE7C3C79D0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Manual_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Manual_Volume)));
    }

    bool Manual_Volume(float &) const;

    bool Manual_Volume(Attrib::TAttrib<float> &) const;

    bool Set_Manual_Volume(const float &);

    // 0x82916DD8
    const float &Max_Bowl_Compression() const
    {
        const TypeOf_Max_Bowl_Compression *value = static_cast<const TypeOf_Max_Bowl_Compression *>(GetAttributePointer(0x57A78D3BE8D47BB3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Bowl_Compression *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Bowl_Compression)));
    }

    bool Max_Bowl_Compression(float &) const;

    bool Max_Bowl_Compression(Attrib::TAttrib<float> &) const;

    bool Set_Max_Bowl_Compression(const float &);

    // 0x82916E38
    const float &Max_Hill_Compression() const
    {
        const TypeOf_Max_Hill_Compression *value = static_cast<const TypeOf_Max_Hill_Compression *>(GetAttributePointer(0x8DD4C3FC8DAF4059ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Hill_Compression *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Hill_Compression)));
    }

    bool Max_Hill_Compression(float &) const;

    bool Max_Hill_Compression(Attrib::TAttrib<float> &) const;

    bool Set_Max_Hill_Compression(const float &);

    // 0x82916E98
    const float &MaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxSpeed;
    }

    bool MaxSpeed(float &) const;

    bool MaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxSpeed(const float &);

    const bool &PreLand_Whoosh_Enabled() const;

    bool PreLand_Whoosh_Enabled(bool &) const;

    bool PreLand_Whoosh_Enabled(Attrib::TAttrib<bool> &) const;

    bool Set_PreLand_Whoosh_Enabled(const bool &);

    // 0x82916EA8
    const int &Push_Attack() const
    {
        const TypeOf_Push_Attack *value = static_cast<const TypeOf_Push_Attack *>(GetAttributePointer(0xB3D7468820AFC661ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Attack *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Attack)));
    }

    bool Push_Attack(int &) const;

    bool Push_Attack(Attrib::TAttrib<int> &) const;

    bool Set_Push_Attack(const int &);

    // 0x82916F08
    const int &Push_Decay() const
    {
        const TypeOf_Push_Decay *value = static_cast<const TypeOf_Push_Decay *>(GetAttributePointer(0x0C3D5DBC262ED276ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Decay *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Decay)));
    }

    bool Push_Decay(int &) const;

    bool Push_Decay(Attrib::TAttrib<int> &) const;

    bool Set_Push_Decay(const int &);

    // 0x82916F68
    const float &Push_Factor() const
    {
        const TypeOf_Push_Factor *value = static_cast<const TypeOf_Push_Factor *>(GetAttributePointer(0xE239B03F0E890686ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Factor *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Factor)));
    }

    bool Push_Factor(float &) const;

    bool Push_Factor(Attrib::TAttrib<float> &) const;

    bool Set_Push_Factor(const float &);

    // 0x82916FC8
    const float &Push_Factor_At_Max() const
    {
        const TypeOf_Push_Factor_At_Max *value = static_cast<const TypeOf_Push_Factor_At_Max *>(GetAttributePointer(0xB87ECDDAAB0F8404ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Factor_At_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Factor_At_Max)));
    }

    bool Push_Factor_At_Max(float &) const;

    bool Push_Factor_At_Max(Attrib::TAttrib<float> &) const;

    bool Set_Push_Factor_At_Max(const float &);

    // 0x82917028
    const int &Push_Frequency_Attack() const
    {
        const TypeOf_Push_Frequency_Attack *value = static_cast<const TypeOf_Push_Frequency_Attack *>(GetAttributePointer(0x09A5CC79BA2178E7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Frequency_Attack *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Frequency_Attack)));
    }

    bool Push_Frequency_Attack(int &) const;

    bool Push_Frequency_Attack(Attrib::TAttrib<int> &) const;

    bool Set_Push_Frequency_Attack(const int &);

    // 0x82917088
    const int &Push_Frequency_Decay() const
    {
        const TypeOf_Push_Frequency_Decay *value = static_cast<const TypeOf_Push_Frequency_Decay *>(GetAttributePointer(0xDB597F672CA47138ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Frequency_Decay *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Frequency_Decay)));
    }

    bool Push_Frequency_Decay(int &) const;

    bool Push_Frequency_Decay(Attrib::TAttrib<int> &) const;

    bool Set_Push_Frequency_Decay(const int &);

    // 0x829170E8
    const float &Push_Frequency_Shift() const
    {
        const TypeOf_Push_Frequency_Shift *value = static_cast<const TypeOf_Push_Frequency_Shift *>(GetAttributePointer(0xC658A7923FC7B99Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Frequency_Shift *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Frequency_Shift)));
    }

    bool Push_Frequency_Shift(float &) const;

    bool Push_Frequency_Shift(Attrib::TAttrib<float> &) const;

    bool Set_Push_Frequency_Shift(const float &);

    // 0x82917148
    const float &Push_Frequency_Shift_At_Max() const
    {
        const TypeOf_Push_Frequency_Shift_At_Max *value = static_cast<const TypeOf_Push_Frequency_Shift_At_Max *>(GetAttributePointer(0xA15AD56E225ADBA6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Frequency_Shift_At_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Frequency_Shift_At_Max)));
    }

    bool Push_Frequency_Shift_At_Max(float &) const;

    bool Push_Frequency_Shift_At_Max(Attrib::TAttrib<float> &) const;

    bool Set_Push_Frequency_Shift_At_Max(const float &);

    // 0x829171A8
    const int &Push_Frequency_Sustain() const
    {
        const TypeOf_Push_Frequency_Sustain *value = static_cast<const TypeOf_Push_Frequency_Sustain *>(GetAttributePointer(0x3206FD96427EA4D2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Frequency_Sustain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Frequency_Sustain)));
    }

    bool Push_Frequency_Sustain(int &) const;

    bool Push_Frequency_Sustain(Attrib::TAttrib<int> &) const;

    bool Set_Push_Frequency_Sustain(const int &);

    // 0x82917208
    const float &Push_Max_Speed() const
    {
        const TypeOf_Push_Max_Speed *value = static_cast<const TypeOf_Push_Max_Speed *>(GetAttributePointer(0x2D751DEB89BB5E33ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Max_Speed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Max_Speed)));
    }

    bool Push_Max_Speed(float &) const;

    bool Push_Max_Speed(Attrib::TAttrib<float> &) const;

    bool Set_Push_Max_Speed(const float &);

    // 0x82917268
    const int &Push_Sustain() const
    {
        const TypeOf_Push_Sustain *value = static_cast<const TypeOf_Push_Sustain *>(GetAttributePointer(0xDAC9DA910EF0316Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Push_Sustain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Push_Sustain)));
    }

    bool Push_Sustain(int &) const;

    bool Push_Sustain(Attrib::TAttrib<int> &) const;

    bool Set_Push_Sustain(const int &);

    // 0x829172C8
    const float &Rattle_MaxSpeed() const
    {
        const TypeOf_Rattle_MaxSpeed *value = static_cast<const TypeOf_Rattle_MaxSpeed *>(GetAttributePointer(0x12275AA8AC4A63FBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Rattle_MaxSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Rattle_MaxSpeed)));
    }

    bool Rattle_MaxSpeed(float &) const;

    bool Rattle_MaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_Rattle_MaxSpeed(const float &);

    // 0x82917328
    const Attrib::Types::Matrix &Speed_Ramp() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Speed_Ramp;
    }

    bool Speed_Ramp(Attrib::Types::Matrix &) const;

    bool Speed_Ramp(Attrib::TAttrib<Attrib::Types::Matrix> &) const;

    bool Set_Speed_Ramp(const Attrib::Types::Matrix &);

    // 0x82917338
    const bool &Squeak_Enabled() const
    {
        const TypeOf_Squeak_Enabled *value = static_cast<const TypeOf_Squeak_Enabled *>(GetAttributePointer(0x9B94B7D66F8DE44Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Squeak_Enabled *>(Attrib::DefaultDataArea(sizeof(TypeOf_Squeak_Enabled)));
    }

    bool Squeak_Enabled(bool &) const;

    bool Squeak_Enabled(Attrib::TAttrib<bool> &) const;

    bool Set_Squeak_Enabled(const bool &);

    // 0x82917398
    const float &Squeak_Max_Angular_Vel() const
    {
        const TypeOf_Squeak_Max_Angular_Vel *value = static_cast<const TypeOf_Squeak_Max_Angular_Vel *>(GetAttributePointer(0xAC87D592E7601134ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Squeak_Max_Angular_Vel *>(Attrib::DefaultDataArea(sizeof(TypeOf_Squeak_Max_Angular_Vel)));
    }

    bool Squeak_Max_Angular_Vel(float &) const;

    bool Squeak_Max_Angular_Vel(Attrib::TAttrib<float> &) const;

    bool Set_Squeak_Max_Angular_Vel(const float &);

    // 0x829173F8
    const int &Squeak_Min_Angle() const
    {
        const TypeOf_Squeak_Min_Angle *value = static_cast<const TypeOf_Squeak_Min_Angle *>(GetAttributePointer(0xA129B33B4A2C7961ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Squeak_Min_Angle *>(Attrib::DefaultDataArea(sizeof(TypeOf_Squeak_Min_Angle)));
    }

    bool Squeak_Min_Angle(int &) const;

    bool Squeak_Min_Angle(Attrib::TAttrib<int> &) const;

    bool Set_Squeak_Min_Angle(const int &);

    const int &Squeak_Vol() const;

    bool Squeak_Vol(int &) const;

    bool Squeak_Vol(Attrib::TAttrib<int> &) const;

    bool Set_Squeak_Vol(const int &);

    // 0x82917458
    const int &Surface_Test() const
    {
        const TypeOf_Surface_Test *value = static_cast<const TypeOf_Surface_Test *>(GetAttributePointer(0x86E36319FEC69C47ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Surface_Test *>(Attrib::DefaultDataArea(sizeof(TypeOf_Surface_Test)));
    }

    bool Surface_Test(int &) const;

    bool Surface_Test(Attrib::TAttrib<int> &) const;

    bool Set_Surface_Test(const int &);

    // 0x829174B8
    const int &Wheels_Test() const
    {
        const TypeOf_Wheels_Test *value = static_cast<const TypeOf_Wheels_Test *>(GetAttributePointer(0x739F4795E24251FDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wheels_Test *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wheels_Test)));
    }

    bool Wheels_Test(int &) const;

    bool Wheels_Test(Attrib::TAttrib<int> &) const;

    bool Set_Wheels_Test(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_skateboard &ConvertFromInstance(const Attrib::Instance &);

    static aud_skateboard &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_SKATEBOARD_H
