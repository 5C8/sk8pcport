// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_splicer: generated accessors for the "aud_splicer" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: water (+ their ancestors).
/// Class key 0x923CCB46EF5BF5BA = Attrib::StringHash64("aud_splicer"); layout 0 bytes, 42 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_SPLICER_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_SPLICER_H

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

class aud_splicer : private Attrib::Instance
{
    typedef DLC_Cartoon_Collisions TypeOf_DLC_Kickup;
    typedef Skate_Collisions TypeOf_DropIn_Lock;
    typedef Skate_Collisions TypeOf_DropIn_Release;
    typedef Skate_Collisions TypeOf_Fast_Concrete_Kickup;
    typedef Skate_Collisions TypeOf_Fast_Wood_Kickup;
    typedef float TypeOf_Foot_Catch_Min_Speed_L1;
    typedef float TypeOf_Foot_Catch_Min_Speed_L2;
    typedef float TypeOf_Foot_Catch_Min_Speed_L3;
    typedef float TypeOf_Foot_Catch_Min_Time;
    typedef float TypeOf_Hand_Grab_Volumes;
    typedef Skate_Metal TypeOf_Key_04B0B78035ED5EC6;
    typedef Skate_Collisions TypeOf_Key_0ACFCB7E532B7A0B;
    typedef Skate_Collisions TypeOf_Key_35D3B06292CDA10B;
    typedef Skate_Collisions TypeOf_Key_3A6CB8809410A268;
    typedef Skate_Collisions TypeOf_Key_3AC5AA2D2010B49C;
    typedef Skate_Collisions TypeOf_Key_4CFF36855CA04B6F;
    typedef Skate_Collisions TypeOf_Key_552899F3BF9927CC;
    typedef DLC_Cartoon_Collisions TypeOf_Key_6A1BD81F0F459809;
    typedef Skate_Collisions TypeOf_Key_6F133132EF3F8063;
    typedef Skate_Collisions TypeOf_Key_7EA37827E4228614;
    typedef float TypeOf_Key_9CD13431903E3719;
    typedef Skate_Collisions TypeOf_Key_A3E8A9381F4222E1;
    typedef Skate_Collisions TypeOf_Key_A7B32EC5FF4997F5;
    typedef Skate_Collisions TypeOf_Key_A7B7AE2A6C25670F;
    typedef Skate_Collisions TypeOf_Key_C0FFD1E535F218E2;
    typedef Skate_Collisions TypeOf_Key_C17485220849574D;
    typedef DLC_Cartoon_Collisions TypeOf_Key_C6FEA2498636C742;
    typedef Skate_Collisions TypeOf_Key_D0D24AA65CC74CC3;
    typedef Skate_Collisions TypeOf_Key_D7D7A208143BC0A4;
    typedef Skate_Collisions TypeOf_Key_DB56952676D7122E;
    typedef Skate_Collisions TypeOf_Key_E518088F4E61203A;
    typedef Skate_Collisions TypeOf_Key_F17EEB71F18CEAF3;
    typedef sk82_cloth_foley TypeOf_Key_F68620B8F062EF17;
    typedef Skate_Collisions TypeOf_Medium_Concrete_Kickup;
    typedef Skate_Collisions TypeOf_Medium_Wood_Kickup;
    typedef float TypeOf_Min_Speed_Fast_Kickup;
    typedef float TypeOf_Min_Speed_Medium_Kickup;
    typedef Skate_Collisions TypeOf_Slow_Concrete_Kickup;
    typedef Skate_Collisions TypeOf_Slow_Wood_Kickup;
    typedef Skate_Collisions TypeOf_Takedown_Hit_Board_Splice;
    typedef sk82_cloth_foley TypeOf_Takedown_Swing_Board_Splice;
    typedef sk82_cloth_foley TypeOf_UnderFlip_Splice;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x923CCB46EF5BF5BAull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_splicer");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_splicer");
    }

    aud_splicer(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_splicer(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~aud_splicer()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x86E68FACCCA89F76
    const TypeOf_DLC_Kickup &DLC_Kickup() const
    {
        const TypeOf_DLC_Kickup *value = static_cast<const TypeOf_DLC_Kickup *>(GetAttributePointer(0x86E68FACCCA89F76ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DLC_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_DLC_Kickup)));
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

    // key 0x47CC07A859D6A8C5
    const TypeOf_Fast_Concrete_Kickup &Fast_Concrete_Kickup() const
    {
        const TypeOf_Fast_Concrete_Kickup *value = static_cast<const TypeOf_Fast_Concrete_Kickup *>(GetAttributePointer(0x47CC07A859D6A8C5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Fast_Concrete_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_Fast_Concrete_Kickup)));
    }

    // key 0x72B9F4DE2D0ADC07
    const TypeOf_Fast_Wood_Kickup &Fast_Wood_Kickup() const
    {
        const TypeOf_Fast_Wood_Kickup *value = static_cast<const TypeOf_Fast_Wood_Kickup *>(GetAttributePointer(0x72B9F4DE2D0ADC07ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Fast_Wood_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_Fast_Wood_Kickup)));
    }

    // key 0xB63CC740D29AD118
    const TypeOf_Foot_Catch_Min_Speed_L1 &Foot_Catch_Min_Speed_L1() const
    {
        const TypeOf_Foot_Catch_Min_Speed_L1 *value = static_cast<const TypeOf_Foot_Catch_Min_Speed_L1 *>(GetAttributePointer(0xB63CC740D29AD118ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Min_Speed_L1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Min_Speed_L1)));
    }

    // key 0x7D1CA200987AA109
    const TypeOf_Foot_Catch_Min_Speed_L2 &Foot_Catch_Min_Speed_L2() const
    {
        const TypeOf_Foot_Catch_Min_Speed_L2 *value = static_cast<const TypeOf_Foot_Catch_Min_Speed_L2 *>(GetAttributePointer(0x7D1CA200987AA109ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Min_Speed_L2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Min_Speed_L2)));
    }

    // key 0xE1F87C4937E3CCA2
    const TypeOf_Foot_Catch_Min_Speed_L3 &Foot_Catch_Min_Speed_L3() const
    {
        const TypeOf_Foot_Catch_Min_Speed_L3 *value = static_cast<const TypeOf_Foot_Catch_Min_Speed_L3 *>(GetAttributePointer(0xE1F87C4937E3CCA2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Min_Speed_L3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Min_Speed_L3)));
    }

    // key 0x6BFB6A3F22AAF797
    const TypeOf_Foot_Catch_Min_Time &Foot_Catch_Min_Time() const
    {
        const TypeOf_Foot_Catch_Min_Time *value = static_cast<const TypeOf_Foot_Catch_Min_Time *>(GetAttributePointer(0x6BFB6A3F22AAF797ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Min_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Min_Time)));
    }

    // key 0x25DCB888413D570D, array (max 2)
    const TypeOf_Hand_Grab_Volumes &Hand_Grab_Volumes(unsigned int index) const
    {
        const TypeOf_Hand_Grab_Volumes *value = static_cast<const TypeOf_Hand_Grab_Volumes *>(GetAttributePointer(0x25DCB888413D570Dull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Hand_Grab_Volumes *>(Attrib::DefaultDataArea(sizeof(TypeOf_Hand_Grab_Volumes)));
    }

    unsigned int Num_Hand_Grab_Volumes() const
    {
        return Get(0x25DCB888413D570Dull).GetLength();
    }

    // key 0x04B0B78035ED5EC6
    const TypeOf_Key_04B0B78035ED5EC6 &Key_04B0B78035ED5EC6() const
    {
        const TypeOf_Key_04B0B78035ED5EC6 *value = static_cast<const TypeOf_Key_04B0B78035ED5EC6 *>(GetAttributePointer(0x04B0B78035ED5EC6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_04B0B78035ED5EC6 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_04B0B78035ED5EC6)));
    }

    // key 0x0ACFCB7E532B7A0B, array (max 3)
    const TypeOf_Key_0ACFCB7E532B7A0B &Key_0ACFCB7E532B7A0B(unsigned int index) const
    {
        const TypeOf_Key_0ACFCB7E532B7A0B *value = static_cast<const TypeOf_Key_0ACFCB7E532B7A0B *>(GetAttributePointer(0x0ACFCB7E532B7A0Bull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_0ACFCB7E532B7A0B *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_0ACFCB7E532B7A0B)));
    }

    unsigned int Num_Key_0ACFCB7E532B7A0B() const
    {
        return Get(0x0ACFCB7E532B7A0Bull).GetLength();
    }

    // key 0x35D3B06292CDA10B
    const TypeOf_Key_35D3B06292CDA10B &Key_35D3B06292CDA10B() const
    {
        const TypeOf_Key_35D3B06292CDA10B *value = static_cast<const TypeOf_Key_35D3B06292CDA10B *>(GetAttributePointer(0x35D3B06292CDA10Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_35D3B06292CDA10B *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_35D3B06292CDA10B)));
    }

    // key 0x3A6CB8809410A268
    const TypeOf_Key_3A6CB8809410A268 &Key_3A6CB8809410A268() const
    {
        const TypeOf_Key_3A6CB8809410A268 *value = static_cast<const TypeOf_Key_3A6CB8809410A268 *>(GetAttributePointer(0x3A6CB8809410A268ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_3A6CB8809410A268 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_3A6CB8809410A268)));
    }

    // key 0x3AC5AA2D2010B49C, array (max 3)
    const TypeOf_Key_3AC5AA2D2010B49C &Key_3AC5AA2D2010B49C(unsigned int index) const
    {
        const TypeOf_Key_3AC5AA2D2010B49C *value = static_cast<const TypeOf_Key_3AC5AA2D2010B49C *>(GetAttributePointer(0x3AC5AA2D2010B49Cull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_3AC5AA2D2010B49C *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_3AC5AA2D2010B49C)));
    }

    unsigned int Num_Key_3AC5AA2D2010B49C() const
    {
        return Get(0x3AC5AA2D2010B49Cull).GetLength();
    }

    // key 0x4CFF36855CA04B6F, array (max 3)
    const TypeOf_Key_4CFF36855CA04B6F &Key_4CFF36855CA04B6F(unsigned int index) const
    {
        const TypeOf_Key_4CFF36855CA04B6F *value = static_cast<const TypeOf_Key_4CFF36855CA04B6F *>(GetAttributePointer(0x4CFF36855CA04B6Full, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_4CFF36855CA04B6F *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_4CFF36855CA04B6F)));
    }

    unsigned int Num_Key_4CFF36855CA04B6F() const
    {
        return Get(0x4CFF36855CA04B6Full).GetLength();
    }

    // key 0x552899F3BF9927CC
    const TypeOf_Key_552899F3BF9927CC &Key_552899F3BF9927CC() const
    {
        const TypeOf_Key_552899F3BF9927CC *value = static_cast<const TypeOf_Key_552899F3BF9927CC *>(GetAttributePointer(0x552899F3BF9927CCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_552899F3BF9927CC *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_552899F3BF9927CC)));
    }

    // key 0x6A1BD81F0F459809
    const TypeOf_Key_6A1BD81F0F459809 &Key_6A1BD81F0F459809() const
    {
        const TypeOf_Key_6A1BD81F0F459809 *value = static_cast<const TypeOf_Key_6A1BD81F0F459809 *>(GetAttributePointer(0x6A1BD81F0F459809ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_6A1BD81F0F459809 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_6A1BD81F0F459809)));
    }

    // key 0x6F133132EF3F8063, array (max 3)
    const TypeOf_Key_6F133132EF3F8063 &Key_6F133132EF3F8063(unsigned int index) const
    {
        const TypeOf_Key_6F133132EF3F8063 *value = static_cast<const TypeOf_Key_6F133132EF3F8063 *>(GetAttributePointer(0x6F133132EF3F8063ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_6F133132EF3F8063 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_6F133132EF3F8063)));
    }

    unsigned int Num_Key_6F133132EF3F8063() const
    {
        return Get(0x6F133132EF3F8063ull).GetLength();
    }

    // key 0x7EA37827E4228614, array (max 3)
    const TypeOf_Key_7EA37827E4228614 &Key_7EA37827E4228614(unsigned int index) const
    {
        const TypeOf_Key_7EA37827E4228614 *value = static_cast<const TypeOf_Key_7EA37827E4228614 *>(GetAttributePointer(0x7EA37827E4228614ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_7EA37827E4228614 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_7EA37827E4228614)));
    }

    unsigned int Num_Key_7EA37827E4228614() const
    {
        return Get(0x7EA37827E4228614ull).GetLength();
    }

    // key 0x9CD13431903E3719
    const TypeOf_Key_9CD13431903E3719 &Key_9CD13431903E3719() const
    {
        const TypeOf_Key_9CD13431903E3719 *value = static_cast<const TypeOf_Key_9CD13431903E3719 *>(GetAttributePointer(0x9CD13431903E3719ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_9CD13431903E3719 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_9CD13431903E3719)));
    }

    // key 0xA3E8A9381F4222E1
    const TypeOf_Key_A3E8A9381F4222E1 &Key_A3E8A9381F4222E1() const
    {
        const TypeOf_Key_A3E8A9381F4222E1 *value = static_cast<const TypeOf_Key_A3E8A9381F4222E1 *>(GetAttributePointer(0xA3E8A9381F4222E1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A3E8A9381F4222E1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A3E8A9381F4222E1)));
    }

    // key 0xA7B32EC5FF4997F5
    const TypeOf_Key_A7B32EC5FF4997F5 &Key_A7B32EC5FF4997F5() const
    {
        const TypeOf_Key_A7B32EC5FF4997F5 *value = static_cast<const TypeOf_Key_A7B32EC5FF4997F5 *>(GetAttributePointer(0xA7B32EC5FF4997F5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A7B32EC5FF4997F5 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A7B32EC5FF4997F5)));
    }

    // key 0xA7B7AE2A6C25670F
    const TypeOf_Key_A7B7AE2A6C25670F &Key_A7B7AE2A6C25670F() const
    {
        const TypeOf_Key_A7B7AE2A6C25670F *value = static_cast<const TypeOf_Key_A7B7AE2A6C25670F *>(GetAttributePointer(0xA7B7AE2A6C25670Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A7B7AE2A6C25670F *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A7B7AE2A6C25670F)));
    }

    // key 0xC0FFD1E535F218E2
    const TypeOf_Key_C0FFD1E535F218E2 &Key_C0FFD1E535F218E2() const
    {
        const TypeOf_Key_C0FFD1E535F218E2 *value = static_cast<const TypeOf_Key_C0FFD1E535F218E2 *>(GetAttributePointer(0xC0FFD1E535F218E2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_C0FFD1E535F218E2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_C0FFD1E535F218E2)));
    }

    // key 0xC17485220849574D
    const TypeOf_Key_C17485220849574D &Key_C17485220849574D() const
    {
        const TypeOf_Key_C17485220849574D *value = static_cast<const TypeOf_Key_C17485220849574D *>(GetAttributePointer(0xC17485220849574Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_C17485220849574D *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_C17485220849574D)));
    }

    // key 0xC6FEA2498636C742
    const TypeOf_Key_C6FEA2498636C742 &Key_C6FEA2498636C742() const
    {
        const TypeOf_Key_C6FEA2498636C742 *value = static_cast<const TypeOf_Key_C6FEA2498636C742 *>(GetAttributePointer(0xC6FEA2498636C742ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_C6FEA2498636C742 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_C6FEA2498636C742)));
    }

    // key 0xD0D24AA65CC74CC3
    const TypeOf_Key_D0D24AA65CC74CC3 &Key_D0D24AA65CC74CC3() const
    {
        const TypeOf_Key_D0D24AA65CC74CC3 *value = static_cast<const TypeOf_Key_D0D24AA65CC74CC3 *>(GetAttributePointer(0xD0D24AA65CC74CC3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_D0D24AA65CC74CC3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_D0D24AA65CC74CC3)));
    }

    // key 0xD7D7A208143BC0A4
    const TypeOf_Key_D7D7A208143BC0A4 &Key_D7D7A208143BC0A4() const
    {
        const TypeOf_Key_D7D7A208143BC0A4 *value = static_cast<const TypeOf_Key_D7D7A208143BC0A4 *>(GetAttributePointer(0xD7D7A208143BC0A4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_D7D7A208143BC0A4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_D7D7A208143BC0A4)));
    }

    // key 0xDB56952676D7122E, array (max 3)
    const TypeOf_Key_DB56952676D7122E &Key_DB56952676D7122E(unsigned int index) const
    {
        const TypeOf_Key_DB56952676D7122E *value = static_cast<const TypeOf_Key_DB56952676D7122E *>(GetAttributePointer(0xDB56952676D7122Eull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_DB56952676D7122E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_DB56952676D7122E)));
    }

    unsigned int Num_Key_DB56952676D7122E() const
    {
        return Get(0xDB56952676D7122Eull).GetLength();
    }

    // key 0xE518088F4E61203A, array (max 3)
    const TypeOf_Key_E518088F4E61203A &Key_E518088F4E61203A(unsigned int index) const
    {
        const TypeOf_Key_E518088F4E61203A *value = static_cast<const TypeOf_Key_E518088F4E61203A *>(GetAttributePointer(0xE518088F4E61203Aull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_E518088F4E61203A *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_E518088F4E61203A)));
    }

    unsigned int Num_Key_E518088F4E61203A() const
    {
        return Get(0xE518088F4E61203Aull).GetLength();
    }

    // key 0xF17EEB71F18CEAF3
    const TypeOf_Key_F17EEB71F18CEAF3 &Key_F17EEB71F18CEAF3() const
    {
        const TypeOf_Key_F17EEB71F18CEAF3 *value = static_cast<const TypeOf_Key_F17EEB71F18CEAF3 *>(GetAttributePointer(0xF17EEB71F18CEAF3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_F17EEB71F18CEAF3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_F17EEB71F18CEAF3)));
    }

    // key 0xF68620B8F062EF17
    const TypeOf_Key_F68620B8F062EF17 &Key_F68620B8F062EF17() const
    {
        const TypeOf_Key_F68620B8F062EF17 *value = static_cast<const TypeOf_Key_F68620B8F062EF17 *>(GetAttributePointer(0xF68620B8F062EF17ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_F68620B8F062EF17 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_F68620B8F062EF17)));
    }

    // key 0x0F52513C03942C24
    const TypeOf_Medium_Concrete_Kickup &Medium_Concrete_Kickup() const
    {
        const TypeOf_Medium_Concrete_Kickup *value = static_cast<const TypeOf_Medium_Concrete_Kickup *>(GetAttributePointer(0x0F52513C03942C24ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Medium_Concrete_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_Medium_Concrete_Kickup)));
    }

    // key 0xF3C82D6F82111158
    const TypeOf_Medium_Wood_Kickup &Medium_Wood_Kickup() const
    {
        const TypeOf_Medium_Wood_Kickup *value = static_cast<const TypeOf_Medium_Wood_Kickup *>(GetAttributePointer(0xF3C82D6F82111158ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Medium_Wood_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_Medium_Wood_Kickup)));
    }

    // key 0xF60CC341DB01452A
    const TypeOf_Min_Speed_Fast_Kickup &Min_Speed_Fast_Kickup() const
    {
        const TypeOf_Min_Speed_Fast_Kickup *value = static_cast<const TypeOf_Min_Speed_Fast_Kickup *>(GetAttributePointer(0xF60CC341DB01452Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Min_Speed_Fast_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_Min_Speed_Fast_Kickup)));
    }

    // key 0x61AE1666FE7DF49D
    const TypeOf_Min_Speed_Medium_Kickup &Min_Speed_Medium_Kickup() const
    {
        const TypeOf_Min_Speed_Medium_Kickup *value = static_cast<const TypeOf_Min_Speed_Medium_Kickup *>(GetAttributePointer(0x61AE1666FE7DF49Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Min_Speed_Medium_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_Min_Speed_Medium_Kickup)));
    }

    // key 0xC8AD6743FE4841F3
    const TypeOf_Slow_Concrete_Kickup &Slow_Concrete_Kickup() const
    {
        const TypeOf_Slow_Concrete_Kickup *value = static_cast<const TypeOf_Slow_Concrete_Kickup *>(GetAttributePointer(0xC8AD6743FE4841F3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Slow_Concrete_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_Slow_Concrete_Kickup)));
    }

    // key 0x102F3F03B6B8F544
    const TypeOf_Slow_Wood_Kickup &Slow_Wood_Kickup() const
    {
        const TypeOf_Slow_Wood_Kickup *value = static_cast<const TypeOf_Slow_Wood_Kickup *>(GetAttributePointer(0x102F3F03B6B8F544ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Slow_Wood_Kickup *>(Attrib::DefaultDataArea(sizeof(TypeOf_Slow_Wood_Kickup)));
    }

    // key 0x000DC7C5EDA21360
    const TypeOf_Takedown_Hit_Board_Splice &Takedown_Hit_Board_Splice() const
    {
        const TypeOf_Takedown_Hit_Board_Splice *value = static_cast<const TypeOf_Takedown_Hit_Board_Splice *>(GetAttributePointer(0x000DC7C5EDA21360ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Takedown_Hit_Board_Splice *>(Attrib::DefaultDataArea(sizeof(TypeOf_Takedown_Hit_Board_Splice)));
    }

    // key 0xE132C032F6F2E434
    const TypeOf_Takedown_Swing_Board_Splice &Takedown_Swing_Board_Splice() const
    {
        const TypeOf_Takedown_Swing_Board_Splice *value = static_cast<const TypeOf_Takedown_Swing_Board_Splice *>(GetAttributePointer(0xE132C032F6F2E434ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Takedown_Swing_Board_Splice *>(Attrib::DefaultDataArea(sizeof(TypeOf_Takedown_Swing_Board_Splice)));
    }

    // key 0x95380CD07CD421B7
    const TypeOf_UnderFlip_Splice &UnderFlip_Splice() const
    {
        const TypeOf_UnderFlip_Splice *value = static_cast<const TypeOf_UnderFlip_Splice *>(GetAttributePointer(0x95380CD07CD421B7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UnderFlip_Splice *>(Attrib::DefaultDataArea(sizeof(TypeOf_UnderFlip_Splice)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_SPLICER_H
