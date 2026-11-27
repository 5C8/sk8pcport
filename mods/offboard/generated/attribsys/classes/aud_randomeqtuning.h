// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_randomeqtuning: generated accessors for the "aud_randomeqtuning" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x42AFE160E647167C = Attrib::StringHash64("aud_randomeqtuning"); layout 0 bytes, 34 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_RANDOMEQTUNING_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_RANDOMEQTUNING_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "util/PointGraph.h"
#include "physics/physdata.h"
#include "generated/attribsys/classes/offboard_vault_types.h"   // mods/offboard/generated/attribsys/classes (include root mods/offboard)

namespace Attrib {
namespace Gen {

class aud_randomeqtuning : private Attrib::Instance
{
    typedef Sk8::Audio::eEQChain TypeOf_Board_Flip;
    typedef Sk8::Audio::eEQChain TypeOf_Board_Slide;
    typedef Sk8::Audio::eEQChain TypeOf_Board_Squeaks;
    typedef Sk8::Audio::eEQChain TypeOf_Body_Slide;
    typedef Sk8::Audio::eEQChain TypeOf_Cloth_Falls;
    typedef Sk8::Audio::eEQChain TypeOf_Cloth_Push;
    typedef Sk8::Audio::eEQChain TypeOf_Cloth_Trick;
    typedef Sk8::Audio::eEQChain TypeOf_DropIn_Lock;
    typedef Sk8::Audio::eEQChain TypeOf_DropIn_Release;
    typedef Sk8::Audio::eEQChain TypeOf_Foot_Break;
    typedef Sk8::Audio::eEQChain TypeOf_Foot_Catch;
    typedef Sk8::Audio::eEQChain TypeOf_Foot_Pushes;
    typedef Sk8::Audio::eEQChain TypeOf_Foot_Scrapes;
    typedef Sk8::Audio::eEQChain TypeOf_Foot_Step;
    typedef Sk8::Audio::eEQChain TypeOf_Grinds;
    typedef Sk8::Audio::eEQChain TypeOf_Hand_Grabs;
    typedef Sk8::Audio::eEQChain TypeOf_Key_CCDFABBAEEA33EAE;
    typedef Sk8::Audio::eEQChain TypeOf_Key_D1A87641CCB98787;
    typedef Sk8::Audio::eEQChain TypeOf_Kickups;
    typedef Sk8::Audio::eEQChain TypeOf_LW_Foot_Step;
    typedef Sk8::Audio::eEQChain TypeOf_Lands;
    typedef Sk8::Audio::eEQChain TypeOf_Ollies;
    typedef Sk8::Audio::eEQChain TypeOf_Ped_BodyFalls;
    typedef Sk8::Audio::eEQChain TypeOf_Rolling_AEMS;
    typedef Sk8::Audio::eEQChain TypeOf_Rolling_Grains;
    typedef Sk8::Audio::eEQChain TypeOf_Rolling_Rattle;
    typedef Sk8::Audio::eEQChain TypeOf_SOS_Rattle;
    typedef Sk8::Audio::eEQChain TypeOf_Seams;
    typedef Sk8::Audio::eEQChain TypeOf_Tail_Drag;
    typedef Sk8::Audio::eEQChain TypeOf_Takedown_Hits;
    typedef Sk8::Audio::eEQChain TypeOf_Takedown_Swings;
    typedef Sk8::Audio::eEQChain TypeOf_Wheel_Skid;
    typedef Sk8::Audio::eEQChain TypeOf_Wheel_Spins;
    typedef Sk8::Audio::eEQChain TypeOf_Wind;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x42AFE160E647167Cull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_randomeqtuning");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_randomeqtuning");
    }

    aud_randomeqtuning(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_randomeqtuning(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~aud_randomeqtuning()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xD9BE1F2F1A72FEE8
    const TypeOf_Board_Flip &Board_Flip() const
    {
        const TypeOf_Board_Flip *value = static_cast<const TypeOf_Board_Flip *>(GetAttributePointer(0xD9BE1F2F1A72FEE8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Board_Flip *>(Attrib::DefaultDataArea(sizeof(TypeOf_Board_Flip)));
    }

    // key 0xF2B44F93BD91662E
    const TypeOf_Board_Slide &Board_Slide() const
    {
        const TypeOf_Board_Slide *value = static_cast<const TypeOf_Board_Slide *>(GetAttributePointer(0xF2B44F93BD91662Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Board_Slide *>(Attrib::DefaultDataArea(sizeof(TypeOf_Board_Slide)));
    }

    // key 0x22D0D4A5A14FFF7D
    const TypeOf_Board_Squeaks &Board_Squeaks() const
    {
        const TypeOf_Board_Squeaks *value = static_cast<const TypeOf_Board_Squeaks *>(GetAttributePointer(0x22D0D4A5A14FFF7Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Board_Squeaks *>(Attrib::DefaultDataArea(sizeof(TypeOf_Board_Squeaks)));
    }

    // key 0x4A022FEF9905D8F4
    const TypeOf_Body_Slide &Body_Slide() const
    {
        const TypeOf_Body_Slide *value = static_cast<const TypeOf_Body_Slide *>(GetAttributePointer(0x4A022FEF9905D8F4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Body_Slide *>(Attrib::DefaultDataArea(sizeof(TypeOf_Body_Slide)));
    }

    // key 0xE633C8F009CAEFFC
    const TypeOf_Cloth_Falls &Cloth_Falls() const
    {
        const TypeOf_Cloth_Falls *value = static_cast<const TypeOf_Cloth_Falls *>(GetAttributePointer(0xE633C8F009CAEFFCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Cloth_Falls *>(Attrib::DefaultDataArea(sizeof(TypeOf_Cloth_Falls)));
    }

    // key 0xAEA5BA7E64515945
    const TypeOf_Cloth_Push &Cloth_Push() const
    {
        const TypeOf_Cloth_Push *value = static_cast<const TypeOf_Cloth_Push *>(GetAttributePointer(0xAEA5BA7E64515945ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Cloth_Push *>(Attrib::DefaultDataArea(sizeof(TypeOf_Cloth_Push)));
    }

    // key 0x4B6E2D79A8452D9B
    const TypeOf_Cloth_Trick &Cloth_Trick() const
    {
        const TypeOf_Cloth_Trick *value = static_cast<const TypeOf_Cloth_Trick *>(GetAttributePointer(0x4B6E2D79A8452D9Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Cloth_Trick *>(Attrib::DefaultDataArea(sizeof(TypeOf_Cloth_Trick)));
    }

    // key 0x428FDFC2E99FFA65
    const TypeOf_DropIn_Lock &DropIn_Lock() const
    {
        const TypeOf_DropIn_Lock *value = static_cast<const TypeOf_DropIn_Lock *>(GetAttributePointer(0x428FDFC2E99FFA65ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DropIn_Lock *>(Attrib::DefaultDataArea(sizeof(TypeOf_DropIn_Lock)));
    }

    // key 0x2F880F059AB9B151
    const TypeOf_DropIn_Release &DropIn_Release() const
    {
        const TypeOf_DropIn_Release *value = static_cast<const TypeOf_DropIn_Release *>(GetAttributePointer(0x2F880F059AB9B151ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DropIn_Release *>(Attrib::DefaultDataArea(sizeof(TypeOf_DropIn_Release)));
    }

    // key 0xC58CE169C13320CA
    const TypeOf_Foot_Break &Foot_Break() const
    {
        const TypeOf_Foot_Break *value = static_cast<const TypeOf_Foot_Break *>(GetAttributePointer(0xC58CE169C13320CAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Break *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Break)));
    }

    // key 0xF61F2797B24868D9
    const TypeOf_Foot_Catch &Foot_Catch() const
    {
        const TypeOf_Foot_Catch *value = static_cast<const TypeOf_Foot_Catch *>(GetAttributePointer(0xF61F2797B24868D9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch)));
    }

    // key 0x748CBC9727A5347F
    const TypeOf_Foot_Pushes &Foot_Pushes() const
    {
        const TypeOf_Foot_Pushes *value = static_cast<const TypeOf_Foot_Pushes *>(GetAttributePointer(0x748CBC9727A5347Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Pushes *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Pushes)));
    }

    // key 0x0D73DB849EC8E2B2
    const TypeOf_Foot_Scrapes &Foot_Scrapes() const
    {
        const TypeOf_Foot_Scrapes *value = static_cast<const TypeOf_Foot_Scrapes *>(GetAttributePointer(0x0D73DB849EC8E2B2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Scrapes *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Scrapes)));
    }

    // key 0xC014A21D0FF6EDBA
    const TypeOf_Foot_Step &Foot_Step() const
    {
        const TypeOf_Foot_Step *value = static_cast<const TypeOf_Foot_Step *>(GetAttributePointer(0xC014A21D0FF6EDBAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Step *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Step)));
    }

    // key 0xD489344CEDEE5036
    const TypeOf_Grinds &Grinds() const
    {
        const TypeOf_Grinds *value = static_cast<const TypeOf_Grinds *>(GetAttributePointer(0xD489344CEDEE5036ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Grinds *>(Attrib::DefaultDataArea(sizeof(TypeOf_Grinds)));
    }

    // key 0xED52262DABB5DE4C
    const TypeOf_Hand_Grabs &Hand_Grabs() const
    {
        const TypeOf_Hand_Grabs *value = static_cast<const TypeOf_Hand_Grabs *>(GetAttributePointer(0xED52262DABB5DE4Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Hand_Grabs *>(Attrib::DefaultDataArea(sizeof(TypeOf_Hand_Grabs)));
    }

    // key 0xCCDFABBAEEA33EAE
    const TypeOf_Key_CCDFABBAEEA33EAE &Key_CCDFABBAEEA33EAE() const
    {
        const TypeOf_Key_CCDFABBAEEA33EAE *value = static_cast<const TypeOf_Key_CCDFABBAEEA33EAE *>(GetAttributePointer(0xCCDFABBAEEA33EAEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_CCDFABBAEEA33EAE *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_CCDFABBAEEA33EAE)));
    }

    // key 0xD1A87641CCB98787
    const TypeOf_Key_D1A87641CCB98787 &Key_D1A87641CCB98787() const
    {
        const TypeOf_Key_D1A87641CCB98787 *value = static_cast<const TypeOf_Key_D1A87641CCB98787 *>(GetAttributePointer(0xD1A87641CCB98787ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_D1A87641CCB98787 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_D1A87641CCB98787)));
    }

    // key 0x55DA01533B378EFA
    const TypeOf_Kickups &Kickups() const
    {
        const TypeOf_Kickups *value = static_cast<const TypeOf_Kickups *>(GetAttributePointer(0x55DA01533B378EFAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Kickups *>(Attrib::DefaultDataArea(sizeof(TypeOf_Kickups)));
    }

    // key 0xA9023782094771B5
    const TypeOf_LW_Foot_Step &LW_Foot_Step() const
    {
        const TypeOf_LW_Foot_Step *value = static_cast<const TypeOf_LW_Foot_Step *>(GetAttributePointer(0xA9023782094771B5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LW_Foot_Step *>(Attrib::DefaultDataArea(sizeof(TypeOf_LW_Foot_Step)));
    }

    // key 0x9326AEAC6E053997
    const TypeOf_Lands &Lands() const
    {
        const TypeOf_Lands *value = static_cast<const TypeOf_Lands *>(GetAttributePointer(0x9326AEAC6E053997ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Lands *>(Attrib::DefaultDataArea(sizeof(TypeOf_Lands)));
    }

    // key 0xE34B48082B5BF185
    const TypeOf_Ollies &Ollies() const
    {
        const TypeOf_Ollies *value = static_cast<const TypeOf_Ollies *>(GetAttributePointer(0xE34B48082B5BF185ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollies *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollies)));
    }

    // key 0xB2C4F86A53963BA2
    const TypeOf_Ped_BodyFalls &Ped_BodyFalls() const
    {
        const TypeOf_Ped_BodyFalls *value = static_cast<const TypeOf_Ped_BodyFalls *>(GetAttributePointer(0xB2C4F86A53963BA2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ped_BodyFalls *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ped_BodyFalls)));
    }

    // key 0x46321AD5724BCC48
    const TypeOf_Rolling_AEMS &Rolling_AEMS() const
    {
        const TypeOf_Rolling_AEMS *value = static_cast<const TypeOf_Rolling_AEMS *>(GetAttributePointer(0x46321AD5724BCC48ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Rolling_AEMS *>(Attrib::DefaultDataArea(sizeof(TypeOf_Rolling_AEMS)));
    }

    // key 0xA5D3ADA63608617F
    const TypeOf_Rolling_Grains &Rolling_Grains() const
    {
        const TypeOf_Rolling_Grains *value = static_cast<const TypeOf_Rolling_Grains *>(GetAttributePointer(0xA5D3ADA63608617Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Rolling_Grains *>(Attrib::DefaultDataArea(sizeof(TypeOf_Rolling_Grains)));
    }

    // key 0xC04832978CDED925
    const TypeOf_Rolling_Rattle &Rolling_Rattle() const
    {
        const TypeOf_Rolling_Rattle *value = static_cast<const TypeOf_Rolling_Rattle *>(GetAttributePointer(0xC04832978CDED925ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Rolling_Rattle *>(Attrib::DefaultDataArea(sizeof(TypeOf_Rolling_Rattle)));
    }

    // key 0x4D30A6CA8C9E1ABC
    const TypeOf_SOS_Rattle &SOS_Rattle() const
    {
        const TypeOf_SOS_Rattle *value = static_cast<const TypeOf_SOS_Rattle *>(GetAttributePointer(0x4D30A6CA8C9E1ABCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SOS_Rattle *>(Attrib::DefaultDataArea(sizeof(TypeOf_SOS_Rattle)));
    }

    // key 0x5A837C613E3F41DC
    const TypeOf_Seams &Seams() const
    {
        const TypeOf_Seams *value = static_cast<const TypeOf_Seams *>(GetAttributePointer(0x5A837C613E3F41DCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Seams *>(Attrib::DefaultDataArea(sizeof(TypeOf_Seams)));
    }

    // key 0x2DBD9ED0AD824844
    const TypeOf_Tail_Drag &Tail_Drag() const
    {
        const TypeOf_Tail_Drag *value = static_cast<const TypeOf_Tail_Drag *>(GetAttributePointer(0x2DBD9ED0AD824844ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Tail_Drag *>(Attrib::DefaultDataArea(sizeof(TypeOf_Tail_Drag)));
    }

    // key 0x985A1A2890A77F85
    const TypeOf_Takedown_Hits &Takedown_Hits() const
    {
        const TypeOf_Takedown_Hits *value = static_cast<const TypeOf_Takedown_Hits *>(GetAttributePointer(0x985A1A2890A77F85ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Takedown_Hits *>(Attrib::DefaultDataArea(sizeof(TypeOf_Takedown_Hits)));
    }

    // key 0x660885AD6F8F9AF4
    const TypeOf_Takedown_Swings &Takedown_Swings() const
    {
        const TypeOf_Takedown_Swings *value = static_cast<const TypeOf_Takedown_Swings *>(GetAttributePointer(0x660885AD6F8F9AF4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Takedown_Swings *>(Attrib::DefaultDataArea(sizeof(TypeOf_Takedown_Swings)));
    }

    // key 0xF52450E504250254
    const TypeOf_Wheel_Skid &Wheel_Skid() const
    {
        const TypeOf_Wheel_Skid *value = static_cast<const TypeOf_Wheel_Skid *>(GetAttributePointer(0xF52450E504250254ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wheel_Skid *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wheel_Skid)));
    }

    // key 0x55E6488906A2E330
    const TypeOf_Wheel_Spins &Wheel_Spins() const
    {
        const TypeOf_Wheel_Spins *value = static_cast<const TypeOf_Wheel_Spins *>(GetAttributePointer(0x55E6488906A2E330ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wheel_Spins *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wheel_Spins)));
    }

    // key 0xC1DC8556BA66CDCD
    const TypeOf_Wind &Wind() const
    {
        const TypeOf_Wind *value = static_cast<const TypeOf_Wind *>(GetAttributePointer(0xC1DC8556BA66CDCDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wind *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wind)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_RANDOMEQTUNING_H
