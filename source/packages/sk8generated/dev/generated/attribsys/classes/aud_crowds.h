// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_crowds: generated accessors for the "aud_crowds" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_CROWDS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_CROWDS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"
#include "rw/math/vpu/vector3.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of a contest crowd: crowd type, crowd SFX, crowd and venue size, volumes (master,
/// applause, cheer and ohh, each also for NPCs, murmur, negative reaction, dry and wet), the cheer
/// and ohh intensity envelopes over the score, the maximum cheer and ohh scores, the minimum cheer
/// threshold, the NPC handicap, murmur excite and decline behaviour, and a test location; read by
/// Sk8::Audio::AudioSystem (GetCrowdThresholds, AudioMissionKeyChanged),
/// Sk8::Audio::CSTATEMGR_Crowd and Sk8::Audio::SFXObj_Crowd.
class aud_crowds : private Attrib::Instance
{
    typedef float TypeOf_applause_volume;
    typedef Sk8::PointNegGraphData4 TypeOf_cheer_intensity_envelope;
    typedef float TypeOf_cheer_volume;
    typedef float TypeOf_cheer_volume_npc;
    typedef Sk8::Audio::eCrowdSFX TypeOf_crowd_sfx;
    typedef short TypeOf_crowd_size;
    typedef Sk8::Audio::eCrowdType TypeOf_crowd_type;
    typedef float TypeOf_dry_volume;
    typedef float TypeOf_master_volume;
    typedef int TypeOf_maximum_cheer_score;
    typedef unsigned int TypeOf_maximum_ohh_score;
    typedef int TypeOf_minimum_cheer_threshold;
    typedef float TypeOf_murmur_decline_delay;
    typedef short TypeOf_murmur_decline_target;
    typedef float TypeOf_murmur_decline_time;
    typedef short TypeOf_murmur_excite_increment;
    typedef short TypeOf_murmur_excite_threshold;
    typedef float TypeOf_murmur_volume;
    typedef float TypeOf_neg_reax_volume;
    typedef float TypeOf_npc_handicap;
    typedef Sk8::PointNegGraphData4 TypeOf_ohh_intensity_envelope;
    typedef float TypeOf_ohh_volume;
    typedef float TypeOf_ohh_volume_npc;
    typedef rw::math::vpu::Vector3 TypeOf_test_location;
    typedef short TypeOf_venue_size;
    typedef float TypeOf_wet_volume;

public:
    // 0x828B93B8
    static unsigned __int64 ClassKey()
    {
        return 0xF35366A61ECC673Dull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_crowds(unsigned __int64, unsigned int);

    aud_crowds(const Attrib::RefSpec &, unsigned int);

    aud_crowds(const Attrib::Instance &);

    // 0x828B9368
    aud_crowds(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828B93A8
    ~aud_crowds()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CCAB0
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828B93B0
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_crowds &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_crowds &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_crowds &) const;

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

    const float &applause_volume() const;

    bool applause_volume(float &) const;

    bool applause_volume(Attrib::TAttrib<float> &) const;

    bool Set_applause_volume(const float &);

    const Sk8::PointNegGraphData4 &cheer_intensity_envelope(unsigned int) const;

    bool cheer_intensity_envelope(Sk8::PointNegGraphData4 &, unsigned int) const;

    // 0x829229E8
    bool cheer_intensity_envelope(Attrib::TAttrib<Sk8::PointNegGraphData4> &result) const
    {
        result = Attrib::TAttrib<Sk8::PointNegGraphData4>(Get(0x4B80BD9E1DCA355Aull));
        return result.GetBase().IsValid();
    }

    unsigned int Num_cheer_intensity_envelope() const;

    bool Set_cheer_intensity_envelope(const Sk8::PointNegGraphData4 &, unsigned int);

    const float &cheer_volume() const;

    bool cheer_volume(float &) const;

    bool cheer_volume(Attrib::TAttrib<float> &) const;

    bool Set_cheer_volume(const float &);

    const float &cheer_volume_npc() const;

    bool cheer_volume_npc(float &) const;

    bool cheer_volume_npc(Attrib::TAttrib<float> &) const;

    bool Set_cheer_volume_npc(const float &);

    const Sk8::Audio::eCrowdSFX &crowd_sfx() const;

    bool crowd_sfx(Sk8::Audio::eCrowdSFX &) const;

    bool crowd_sfx(Attrib::TAttrib<enum Sk8::Audio::eCrowdSFX> &) const;

    bool Set_crowd_sfx(const Sk8::Audio::eCrowdSFX &);

    const short &crowd_size() const;

    bool crowd_size(short &) const;

    bool crowd_size(Attrib::TAttrib<short> &) const;

    bool Set_crowd_size(const short &);

    const Sk8::Audio::eCrowdType &crowd_type() const;

    bool crowd_type(Sk8::Audio::eCrowdType &) const;

    bool crowd_type(Attrib::TAttrib<enum Sk8::Audio::eCrowdType> &) const;

    bool Set_crowd_type(const Sk8::Audio::eCrowdType &);

    const float &dry_volume() const;

    bool dry_volume(float &) const;

    bool dry_volume(Attrib::TAttrib<float> &) const;

    bool Set_dry_volume(const float &);

    const float &master_volume() const;

    bool master_volume(float &) const;

    bool master_volume(Attrib::TAttrib<float> &) const;

    bool Set_master_volume(const float &);

    const int &maximum_cheer_score() const;

    // 0x828B93D8
    bool maximum_cheer_score(int &result) const
    {
        const void *value = GetAttributePointer(0x42E9E733427AF21Dull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_maximum_cheer_score *>(value);
            return true;
        }
        return false;
    }

    bool maximum_cheer_score(Attrib::TAttrib<int> &) const;

    bool Set_maximum_cheer_score(const int &);

    const unsigned int &maximum_ohh_score() const;

    // 0x828B9468
    bool maximum_ohh_score(unsigned int &result) const
    {
        const void *value = GetAttributePointer(0xEBCED388E2805C30ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_maximum_ohh_score *>(value);
            return true;
        }
        return false;
    }

    bool maximum_ohh_score(Attrib::TAttrib<unsigned int> &) const;

    bool Set_maximum_ohh_score(const unsigned int &);

    const int &minimum_cheer_threshold() const;

    // 0x82957638
    bool minimum_cheer_threshold(int &result) const
    {
        const void *value = GetAttributePointer(0x7569829348C2B06Dull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_minimum_cheer_threshold *>(value);
            return true;
        }
        return false;
    }

    bool minimum_cheer_threshold(Attrib::TAttrib<int> &) const;

    bool Set_minimum_cheer_threshold(const int &);

    const float &murmur_decline_delay() const;

    bool murmur_decline_delay(float &) const;

    bool murmur_decline_delay(Attrib::TAttrib<float> &) const;

    bool Set_murmur_decline_delay(const float &);

    const short &murmur_decline_target() const;

    bool murmur_decline_target(short &) const;

    bool murmur_decline_target(Attrib::TAttrib<short> &) const;

    bool Set_murmur_decline_target(const short &);

    const float &murmur_decline_time() const;

    bool murmur_decline_time(float &) const;

    bool murmur_decline_time(Attrib::TAttrib<float> &) const;

    bool Set_murmur_decline_time(const float &);

    const short &murmur_excite_increment() const;

    bool murmur_excite_increment(short &) const;

    bool murmur_excite_increment(Attrib::TAttrib<short> &) const;

    bool Set_murmur_excite_increment(const short &);

    const short &murmur_excite_threshold() const;

    bool murmur_excite_threshold(short &) const;

    bool murmur_excite_threshold(Attrib::TAttrib<short> &) const;

    bool Set_murmur_excite_threshold(const short &);

    const float &murmur_volume() const;

    bool murmur_volume(float &) const;

    bool murmur_volume(Attrib::TAttrib<float> &) const;

    bool Set_murmur_volume(const float &);

    const float &neg_reax_volume() const;

    bool neg_reax_volume(float &) const;

    bool neg_reax_volume(Attrib::TAttrib<float> &) const;

    bool Set_neg_reax_volume(const float &);

    const float &npc_handicap() const;

    // 0x828B94F8
    bool npc_handicap(float &result) const
    {
        const void *value = GetAttributePointer(0xAE9244CB530A6F8Aull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_npc_handicap *>(value);
            return true;
        }
        return false;
    }

    bool npc_handicap(Attrib::TAttrib<float> &) const;

    bool Set_npc_handicap(const float &);

    const Sk8::PointNegGraphData4 &ohh_intensity_envelope(unsigned int) const;

    bool ohh_intensity_envelope(Sk8::PointNegGraphData4 &, unsigned int) const;

    // 0x82922A80
    bool ohh_intensity_envelope(Attrib::TAttrib<Sk8::PointNegGraphData4> &result) const
    {
        result = Attrib::TAttrib<Sk8::PointNegGraphData4>(Get(0x7126A24534B8FA26ull));
        return result.GetBase().IsValid();
    }

    unsigned int Num_ohh_intensity_envelope() const;

    bool Set_ohh_intensity_envelope(const Sk8::PointNegGraphData4 &, unsigned int);

    const float &ohh_volume() const;

    bool ohh_volume(float &) const;

    bool ohh_volume(Attrib::TAttrib<float> &) const;

    bool Set_ohh_volume(const float &);

    const float &ohh_volume_npc() const;

    bool ohh_volume_npc(float &) const;

    bool ohh_volume_npc(Attrib::TAttrib<float> &) const;

    bool Set_ohh_volume_npc(const float &);

    const rw::math::vpu::Vector3 &test_location(unsigned int) const;

    bool test_location(rw::math::vpu::Vector3 &, unsigned int) const;

    bool test_location(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    unsigned int Num_test_location() const;

    bool Set_test_location(const rw::math::vpu::Vector3 &, unsigned int);

    const short &venue_size() const;

    bool venue_size(short &) const;

    bool venue_size(Attrib::TAttrib<short> &) const;

    bool Set_venue_size(const short &);

    const float &wet_volume() const;

    bool wet_volume(float &) const;

    bool wet_volume(Attrib::TAttrib<float> &) const;

    bool Set_wet_volume(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_crowds &ConvertFromInstance(const Attrib::Instance &);

    static aud_crowds &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_CROWDS_H
