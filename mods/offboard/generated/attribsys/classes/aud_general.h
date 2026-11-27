// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_general: generated accessors for the "aud_general" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: footstep (+ their ancestors).
/// Class key 0xC1831BDB6CB1B1EA = Attrib::StringHash64("aud_general"); layout 0 bytes, 151 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_GENERAL_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_GENERAL_H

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

class aud_general : private Attrib::Instance
{
    typedef int TypeOf_BoardFlipsVolX;
    typedef int TypeOf_BoardFlipsVolY;
    typedef int TypeOf_BoardFlipsVolZ;
    typedef float TypeOf_BoardSlide_MaxSpeed;
    typedef int TypeOf_BoardSlide_Side_Volume;
    typedef int TypeOf_BoardSlide_Top_Volume;
    typedef float TypeOf_Camera_Offset;
    typedef int TypeOf_EnterVolume;
    typedef int TypeOf_ExitVolume;
    typedef float TypeOf_Foot;
    typedef int TypeOf_FootStepRunThreshold;
    typedef float TypeOf_Fun_Max_Decrease_Second;
    typedef float TypeOf_Fun_Max_Increase_Second;
    typedef const char * TypeOf_GrainFile_Wheels_In_Air;
    typedef float TypeOf_GrainFile_Wheels_In_Air_Length;
    typedef const char * TypeOf_GrainFile_Wheels_In_Air_Seek_Table;
    typedef const char * TypeOf_GrainFile_Wheels_In_Manual;
    typedef float TypeOf_GrainFile_Wheels_In_Manual_Length;
    typedef const char * TypeOf_GrainFile_Wheels_In_Manual_Seek_Table;
    typedef Sk8::Audio::Splices::tCollisionSpliceAttribute TypeOf_Grass_Splice_Tuning;
    typedef float TypeOf_HOM_MinGameSpeed;
    typedef int TypeOf_HOM_TestBank;
    typedef float TypeOf_JumpLandedForces;
    typedef CellPhone_Rings TypeOf_Key_031EFDF991638985;
    typedef sk82_cloth_foley TypeOf_Key_04B91290FBDC9B0C;
    typedef sk82_cloth_foley TypeOf_Key_0730458A198012BB;
    typedef Skate_Metal TypeOf_Key_07D77C3FB9CA800E;
    typedef sk82_cloth_foley TypeOf_Key_0AE1D8B3B204AD4F;
    typedef int TypeOf_Key_0E3106D8F03E0230;
    typedef int TypeOf_Key_25BB5ED14436F719;
    typedef sk82_cloth_foley TypeOf_Key_26E85F5365DCA946;
    typedef sk82_cloth_foley TypeOf_Key_2A4857B6917A6DA5;
    typedef Skate_Metal TypeOf_Key_2D4AB518B123DFCC;
    typedef sk82_cloth_foley TypeOf_Key_2EAB3B3BF179220E;
    typedef sk82_cloth_foley TypeOf_Key_2F15A57657F46419;
    typedef sk82_cloth_foley TypeOf_Key_35B79DF4BE6AE58E;
    typedef Skate_Collisions TypeOf_Key_39A46D66ECDCF93F;
    typedef float TypeOf_Key_3A0C4D3D4E2E3A33;
    typedef Skate_Collisions TypeOf_Key_3ACFF1FA0DD42376;
    typedef sk82_cloth_foley TypeOf_Key_3BBE87D4AD063373;
    typedef int TypeOf_Key_3F813DF06ED7C14D;
    typedef sk82_cloth_foley TypeOf_Key_4C9EA044EBE2FDF1;
    typedef Skate_Collisions TypeOf_Key_530A7EFC33046E1E;
    typedef Skate_Collisions TypeOf_Key_64262DACFE5A8566;
    typedef sk82_cloth_foley TypeOf_Key_64C5D1568CC230C7;
    typedef Skate_Collisions TypeOf_Key_67717E2388A836ED;
    typedef sk82_cloth_foley TypeOf_Key_6B61C043E53C44CB;
    typedef Skate_Metal TypeOf_Key_72E9E3D5F10BC458;
    typedef sk82_cloth_foley TypeOf_Key_834C9CF19DCDF2E9;
    typedef sk82_cloth_foley TypeOf_Key_84DC3A5AC20F8BAB;
    typedef sk82_cloth_foley TypeOf_Key_8555FF5F7BBC9A91;
    typedef Skate_Collisions TypeOf_Key_867E209ACD37725B;
    typedef sk82_cloth_foley TypeOf_Key_87826DD0C10EF899;
    typedef sk82_cloth_foley TypeOf_Key_8B4D0DCD88C69351;
    typedef sk82_cloth_foley TypeOf_Key_8EFD80E6E75E6030;
    typedef sk82_cloth_foley TypeOf_Key_9B5CC5F718BB378C;
    typedef sk82_cloth_foley TypeOf_Key_9D6D2863CFE908C4;
    typedef float TypeOf_Key_A12258EB71B6937A;
    typedef Skate_Collisions TypeOf_Key_A1EF70EAF73E5EF7;
    typedef Skate_Metal TypeOf_Key_A252ECF250ABC01D;
    typedef sk82_cloth_foley TypeOf_Key_A41C276785312BBC;
    typedef Skate_Collisions TypeOf_Key_A925081B59FD4279;
    typedef sk82_cloth_foley TypeOf_Key_AB20E146838D7C78;
    typedef sk82_cloth_foley TypeOf_Key_B17DB39AB5D8E2A9;
    typedef Skate_Collisions TypeOf_Key_B4B42D9375194F70;
    typedef sk82_cloth_foley TypeOf_Key_B7E93C9B41D3623E;
    typedef Skate_Collisions TypeOf_Key_B99012740033005F;
    typedef sk82_cloth_foley TypeOf_Key_BAA1E01CC885DDB8;
    typedef sk82_cloth_foley TypeOf_Key_BD7CC72EED7A1F8E;
    typedef sk82_cloth_foley TypeOf_Key_C73B4B7C3E75036A;
    typedef Skate_Collisions TypeOf_Key_C7474D8E4FF92CD3;
    typedef Skate_Collisions TypeOf_Key_CA06A5910C60AB99;
    typedef Skate_Collisions TypeOf_Key_CE7AE03E0CCC6177;
    typedef Skate_Metal TypeOf_Key_D1A8520741975DFD;
    typedef sk82_cloth_foley TypeOf_Key_E327E0FE1D34B2C9;
    typedef Skate_Collisions TypeOf_Key_E420F7DD48E01E0E;
    typedef float TypeOf_Key_E54D0A9085D6C27B;
    typedef int TypeOf_Key_E82237E2D18B5C5F;
    typedef Skate_Metal TypeOf_Key_E939BD390E23B51D;
    typedef sk82_cloth_foley TypeOf_Key_EC3399A49055DD8D;
    typedef Skate_Collisions TypeOf_Key_F0292A62D280EB40;
    typedef sk82_cloth_foley TypeOf_Key_F8DC5242ECDD251E;
    typedef sk82_cloth_foley TypeOf_Key_FED89B4D0E22EE7F;
    typedef int TypeOf_LWFootStepVolumes;
    typedef float TypeOf_MaxRollingSpeed;
    typedef float TypeOf_MaxSpeed;
    typedef float TypeOf_MaxValueX;
    typedef float TypeOf_MaxValueY;
    typedef float TypeOf_MaxValueZ;
    typedef int TypeOf_Max_Music_VU_Change_Per_Frame;
    typedef int TypeOf_Max_Speech_VU_Change_Per_Frame;
    typedef Sk8::Audio::Splices::tMetalSpliceAttribute TypeOf_Metal_Splice_Tuning;
    typedef int TypeOf_MinInputX;
    typedef int TypeOf_MinInputY;
    typedef int TypeOf_MinInputZ;
    typedef float TypeOf_Music_VU_Mult;
    typedef int TypeOf_Notch_Frequency_Wheels_Away;
    typedef int TypeOf_Notch_Frequency_Wheels_Toward;
    typedef float TypeOf_Notch_Gain;
    typedef float TypeOf_Notch_Q;
    typedef Sk8::PointNegGraphData16 TypeOf_OffBoardAngularFootSpeedConversion;
    typedef Sk8::PointNegGraphData16 TypeOf_OffBoardFootSpeedConversion;
    typedef Sk8::PointNegGraphData16 TypeOf_OffBoardPlayerSpeedConversion;
    typedef int TypeOf_OffBoardVolumes;
    typedef Sk8::PointNegGraphData16 TypeOf_PedestrianSpeedConversion;
    typedef float TypeOf_Pedestrian_UpDownTolerance;
    typedef float TypeOf_Rockstar_Level_Max_Decrease_Second;
    typedef float TypeOf_Rockstar_Level_Max_Increase_Second;
    typedef int TypeOf_Shelf_Frequency;
    typedef float TypeOf_Shelf_Gain_Wheels_Away;
    typedef float TypeOf_Shelf_Gain_Wheels_Toward;
    typedef float TypeOf_Speech_VU_Mult;
    typedef Attrib::RefSpec TypeOf_Temp_DynamicObject_Type;
    typedef int TypeOf_Times_OneFive_Fun;
    typedef int TypeOf_Times_OneFive_Rockstar_Level;
    typedef int TypeOf_Times_Three_Fun;
    typedef int TypeOf_Times_Three_Rockstar_Level;
    typedef int TypeOf_Times_Two_Fun;
    typedef int TypeOf_Times_Two_Rockstar_Level;
    typedef int TypeOf_TrickVol;
    typedef float TypeOf_WheelSlideMaxSpeed;
    typedef float TypeOf_WheelSlideSpeedThreshold;
    typedef Attrib::RefSpec TypeOf_debug_ambience;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_arm_l1_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_arm_l3_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_arm_l4_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_foot_l1_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_foot_l3_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_foot_l4_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_head_l1_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_head_l3_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_head_l4_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_leg_l1_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_leg_l3_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_leg_l4_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_torso_l1_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_torso_l3_priority_tuning;
    typedef Sk8::Audio::tHOMPriority TypeOf_hom_torso_l4_priority_tuning;
    typedef float TypeOf_max_change_azim_rate_per_second;
    typedef float TypeOf_max_change_per_second;
    typedef float TypeOf_max_change_per_second_vehicle;
    typedef float TypeOf_max_delay;
    typedef float TypeOf_max_rate_change;
    typedef float TypeOf_max_relative_velocity;
    typedef float TypeOf_max_relative_velocity_vehicle;
    typedef float TypeOf_music_max_delay;
    typedef Sk8::Audio::sk83::AudioSurfaceMap TypeOf_sfx_map;
    typedef int TypeOf_update_delay_rate;
    typedef int TypeOf_volume_outofbound;
    typedef int TypeOf_volume_prelandwhoosh;
    typedef int TypeOf_volume_wind;

public:
    static unsigned __int64 ClassKey()
    {
        return 0xC1831BDB6CB1B1EAull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_general");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_general");
    }

    aud_general(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_general(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~aud_general()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x13C155A181A55BA4
    const TypeOf_BoardFlipsVolX &BoardFlipsVolX() const
    {
        const TypeOf_BoardFlipsVolX *value = static_cast<const TypeOf_BoardFlipsVolX *>(GetAttributePointer(0x13C155A181A55BA4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardFlipsVolX *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardFlipsVolX)));
    }

    // key 0xD2D0EBAC43842F6D
    const TypeOf_BoardFlipsVolY &BoardFlipsVolY() const
    {
        const TypeOf_BoardFlipsVolY *value = static_cast<const TypeOf_BoardFlipsVolY *>(GetAttributePointer(0xD2D0EBAC43842F6Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardFlipsVolY *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardFlipsVolY)));
    }

    // key 0x99E6FF024834E4C7
    const TypeOf_BoardFlipsVolZ &BoardFlipsVolZ() const
    {
        const TypeOf_BoardFlipsVolZ *value = static_cast<const TypeOf_BoardFlipsVolZ *>(GetAttributePointer(0x99E6FF024834E4C7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardFlipsVolZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardFlipsVolZ)));
    }

    // key 0x9635B780C7472A6E
    const TypeOf_BoardSlide_MaxSpeed &BoardSlide_MaxSpeed() const
    {
        const TypeOf_BoardSlide_MaxSpeed *value = static_cast<const TypeOf_BoardSlide_MaxSpeed *>(GetAttributePointer(0x9635B780C7472A6Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardSlide_MaxSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardSlide_MaxSpeed)));
    }

    // key 0xAB87C3D1EDDDDCBC
    const TypeOf_BoardSlide_Side_Volume &BoardSlide_Side_Volume() const
    {
        const TypeOf_BoardSlide_Side_Volume *value = static_cast<const TypeOf_BoardSlide_Side_Volume *>(GetAttributePointer(0xAB87C3D1EDDDDCBCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardSlide_Side_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardSlide_Side_Volume)));
    }

    // key 0x662CEE73D2E3FE2F
    const TypeOf_BoardSlide_Top_Volume &BoardSlide_Top_Volume() const
    {
        const TypeOf_BoardSlide_Top_Volume *value = static_cast<const TypeOf_BoardSlide_Top_Volume *>(GetAttributePointer(0x662CEE73D2E3FE2Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardSlide_Top_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardSlide_Top_Volume)));
    }

    // key 0xA6F853B935E46E5F
    const TypeOf_Camera_Offset &Camera_Offset() const
    {
        const TypeOf_Camera_Offset *value = static_cast<const TypeOf_Camera_Offset *>(GetAttributePointer(0xA6F853B935E46E5Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Camera_Offset *>(Attrib::DefaultDataArea(sizeof(TypeOf_Camera_Offset)));
    }

    // key 0xFB10048CCDD6ADFA
    const TypeOf_EnterVolume &EnterVolume() const
    {
        const TypeOf_EnterVolume *value = static_cast<const TypeOf_EnterVolume *>(GetAttributePointer(0xFB10048CCDD6ADFAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_EnterVolume *>(Attrib::DefaultDataArea(sizeof(TypeOf_EnterVolume)));
    }

    // key 0x8CE42E5A9388A4C8
    const TypeOf_ExitVolume &ExitVolume() const
    {
        const TypeOf_ExitVolume *value = static_cast<const TypeOf_ExitVolume *>(GetAttributePointer(0x8CE42E5A9388A4C8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ExitVolume *>(Attrib::DefaultDataArea(sizeof(TypeOf_ExitVolume)));
    }

    // key 0x436FA9B255001DF4
    const TypeOf_Foot &Foot() const
    {
        const TypeOf_Foot *value = static_cast<const TypeOf_Foot *>(GetAttributePointer(0x436FA9B255001DF4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot)));
    }

    // key 0x729D6290FB6A8E3B
    const TypeOf_FootStepRunThreshold &FootStepRunThreshold() const
    {
        const TypeOf_FootStepRunThreshold *value = static_cast<const TypeOf_FootStepRunThreshold *>(GetAttributePointer(0x729D6290FB6A8E3Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FootStepRunThreshold *>(Attrib::DefaultDataArea(sizeof(TypeOf_FootStepRunThreshold)));
    }

    // key 0x6B57BD44C0E0B267
    const TypeOf_Fun_Max_Decrease_Second &Fun_Max_Decrease_Second() const
    {
        const TypeOf_Fun_Max_Decrease_Second *value = static_cast<const TypeOf_Fun_Max_Decrease_Second *>(GetAttributePointer(0x6B57BD44C0E0B267ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Fun_Max_Decrease_Second *>(Attrib::DefaultDataArea(sizeof(TypeOf_Fun_Max_Decrease_Second)));
    }

    // key 0x57AED5FBC374D8F1
    const TypeOf_Fun_Max_Increase_Second &Fun_Max_Increase_Second() const
    {
        const TypeOf_Fun_Max_Increase_Second *value = static_cast<const TypeOf_Fun_Max_Increase_Second *>(GetAttributePointer(0x57AED5FBC374D8F1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Fun_Max_Increase_Second *>(Attrib::DefaultDataArea(sizeof(TypeOf_Fun_Max_Increase_Second)));
    }

    // key 0x044FB3ECB9FCB35F
    const TypeOf_GrainFile_Wheels_In_Air &GrainFile_Wheels_In_Air() const
    {
        const TypeOf_GrainFile_Wheels_In_Air *value = static_cast<const TypeOf_GrainFile_Wheels_In_Air *>(GetAttributePointer(0x044FB3ECB9FCB35Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile_Wheels_In_Air *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile_Wheels_In_Air)));
    }

    // key 0xFD874514FD49261E
    const TypeOf_GrainFile_Wheels_In_Air_Length &GrainFile_Wheels_In_Air_Length() const
    {
        const TypeOf_GrainFile_Wheels_In_Air_Length *value = static_cast<const TypeOf_GrainFile_Wheels_In_Air_Length *>(GetAttributePointer(0xFD874514FD49261Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile_Wheels_In_Air_Length *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile_Wheels_In_Air_Length)));
    }

    // key 0x82F1E6D5A0300576
    const TypeOf_GrainFile_Wheels_In_Air_Seek_Table &GrainFile_Wheels_In_Air_Seek_Table() const
    {
        const TypeOf_GrainFile_Wheels_In_Air_Seek_Table *value = static_cast<const TypeOf_GrainFile_Wheels_In_Air_Seek_Table *>(GetAttributePointer(0x82F1E6D5A0300576ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile_Wheels_In_Air_Seek_Table *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile_Wheels_In_Air_Seek_Table)));
    }

    // key 0x243117D2CD2EDC70
    const TypeOf_GrainFile_Wheels_In_Manual &GrainFile_Wheels_In_Manual() const
    {
        const TypeOf_GrainFile_Wheels_In_Manual *value = static_cast<const TypeOf_GrainFile_Wheels_In_Manual *>(GetAttributePointer(0x243117D2CD2EDC70ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile_Wheels_In_Manual *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile_Wheels_In_Manual)));
    }

    // key 0x8CC31309D10F1763
    const TypeOf_GrainFile_Wheels_In_Manual_Length &GrainFile_Wheels_In_Manual_Length() const
    {
        const TypeOf_GrainFile_Wheels_In_Manual_Length *value = static_cast<const TypeOf_GrainFile_Wheels_In_Manual_Length *>(GetAttributePointer(0x8CC31309D10F1763ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile_Wheels_In_Manual_Length *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile_Wheels_In_Manual_Length)));
    }

    // key 0x6CD2B3AB6ACF77C4
    const TypeOf_GrainFile_Wheels_In_Manual_Seek_Table &GrainFile_Wheels_In_Manual_Seek_Table() const
    {
        const TypeOf_GrainFile_Wheels_In_Manual_Seek_Table *value = static_cast<const TypeOf_GrainFile_Wheels_In_Manual_Seek_Table *>(GetAttributePointer(0x6CD2B3AB6ACF77C4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrainFile_Wheels_In_Manual_Seek_Table *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrainFile_Wheels_In_Manual_Seek_Table)));
    }

    // key 0x60B043CCA6F211C3, array (max 65535)
    const TypeOf_Grass_Splice_Tuning &Grass_Splice_Tuning(unsigned int index) const
    {
        const TypeOf_Grass_Splice_Tuning *value = static_cast<const TypeOf_Grass_Splice_Tuning *>(GetAttributePointer(0x60B043CCA6F211C3ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Grass_Splice_Tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_Grass_Splice_Tuning)));
    }

    unsigned int Num_Grass_Splice_Tuning() const
    {
        return Get(0x60B043CCA6F211C3ull).GetLength();
    }

    // key 0x4BD3E0CCEA90BE26
    const TypeOf_HOM_MinGameSpeed &HOM_MinGameSpeed() const
    {
        const TypeOf_HOM_MinGameSpeed *value = static_cast<const TypeOf_HOM_MinGameSpeed *>(GetAttributePointer(0x4BD3E0CCEA90BE26ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_MinGameSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_MinGameSpeed)));
    }

    // key 0xAEF5F45BC70388FF
    const TypeOf_HOM_TestBank &HOM_TestBank() const
    {
        const TypeOf_HOM_TestBank *value = static_cast<const TypeOf_HOM_TestBank *>(GetAttributePointer(0xAEF5F45BC70388FFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_TestBank *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_TestBank)));
    }

    // key 0x7385078DD3C063BA, array (max 3)
    const TypeOf_JumpLandedForces &JumpLandedForces(unsigned int index) const
    {
        const TypeOf_JumpLandedForces *value = static_cast<const TypeOf_JumpLandedForces *>(GetAttributePointer(0x7385078DD3C063BAull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_JumpLandedForces *>(Attrib::DefaultDataArea(sizeof(TypeOf_JumpLandedForces)));
    }

    unsigned int Num_JumpLandedForces() const
    {
        return Get(0x7385078DD3C063BAull).GetLength();
    }

    // key 0x031EFDF991638985
    const TypeOf_Key_031EFDF991638985 &Key_031EFDF991638985() const
    {
        const TypeOf_Key_031EFDF991638985 *value = static_cast<const TypeOf_Key_031EFDF991638985 *>(GetAttributePointer(0x031EFDF991638985ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_031EFDF991638985 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_031EFDF991638985)));
    }

    // key 0x04B91290FBDC9B0C
    const TypeOf_Key_04B91290FBDC9B0C &Key_04B91290FBDC9B0C() const
    {
        const TypeOf_Key_04B91290FBDC9B0C *value = static_cast<const TypeOf_Key_04B91290FBDC9B0C *>(GetAttributePointer(0x04B91290FBDC9B0Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_04B91290FBDC9B0C *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_04B91290FBDC9B0C)));
    }

    // key 0x0730458A198012BB
    const TypeOf_Key_0730458A198012BB &Key_0730458A198012BB() const
    {
        const TypeOf_Key_0730458A198012BB *value = static_cast<const TypeOf_Key_0730458A198012BB *>(GetAttributePointer(0x0730458A198012BBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_0730458A198012BB *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_0730458A198012BB)));
    }

    // key 0x07D77C3FB9CA800E
    const TypeOf_Key_07D77C3FB9CA800E &Key_07D77C3FB9CA800E() const
    {
        const TypeOf_Key_07D77C3FB9CA800E *value = static_cast<const TypeOf_Key_07D77C3FB9CA800E *>(GetAttributePointer(0x07D77C3FB9CA800Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_07D77C3FB9CA800E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_07D77C3FB9CA800E)));
    }

    // key 0x0AE1D8B3B204AD4F
    const TypeOf_Key_0AE1D8B3B204AD4F &Key_0AE1D8B3B204AD4F() const
    {
        const TypeOf_Key_0AE1D8B3B204AD4F *value = static_cast<const TypeOf_Key_0AE1D8B3B204AD4F *>(GetAttributePointer(0x0AE1D8B3B204AD4Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_0AE1D8B3B204AD4F *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_0AE1D8B3B204AD4F)));
    }

    // key 0x0E3106D8F03E0230
    const TypeOf_Key_0E3106D8F03E0230 &Key_0E3106D8F03E0230() const
    {
        const TypeOf_Key_0E3106D8F03E0230 *value = static_cast<const TypeOf_Key_0E3106D8F03E0230 *>(GetAttributePointer(0x0E3106D8F03E0230ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_0E3106D8F03E0230 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_0E3106D8F03E0230)));
    }

    // key 0x25BB5ED14436F719
    const TypeOf_Key_25BB5ED14436F719 &Key_25BB5ED14436F719() const
    {
        const TypeOf_Key_25BB5ED14436F719 *value = static_cast<const TypeOf_Key_25BB5ED14436F719 *>(GetAttributePointer(0x25BB5ED14436F719ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_25BB5ED14436F719 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_25BB5ED14436F719)));
    }

    // key 0x26E85F5365DCA946
    const TypeOf_Key_26E85F5365DCA946 &Key_26E85F5365DCA946() const
    {
        const TypeOf_Key_26E85F5365DCA946 *value = static_cast<const TypeOf_Key_26E85F5365DCA946 *>(GetAttributePointer(0x26E85F5365DCA946ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_26E85F5365DCA946 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_26E85F5365DCA946)));
    }

    // key 0x2A4857B6917A6DA5
    const TypeOf_Key_2A4857B6917A6DA5 &Key_2A4857B6917A6DA5() const
    {
        const TypeOf_Key_2A4857B6917A6DA5 *value = static_cast<const TypeOf_Key_2A4857B6917A6DA5 *>(GetAttributePointer(0x2A4857B6917A6DA5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_2A4857B6917A6DA5 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_2A4857B6917A6DA5)));
    }

    // key 0x2D4AB518B123DFCC
    const TypeOf_Key_2D4AB518B123DFCC &Key_2D4AB518B123DFCC() const
    {
        const TypeOf_Key_2D4AB518B123DFCC *value = static_cast<const TypeOf_Key_2D4AB518B123DFCC *>(GetAttributePointer(0x2D4AB518B123DFCCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_2D4AB518B123DFCC *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_2D4AB518B123DFCC)));
    }

    // key 0x2EAB3B3BF179220E
    const TypeOf_Key_2EAB3B3BF179220E &Key_2EAB3B3BF179220E() const
    {
        const TypeOf_Key_2EAB3B3BF179220E *value = static_cast<const TypeOf_Key_2EAB3B3BF179220E *>(GetAttributePointer(0x2EAB3B3BF179220Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_2EAB3B3BF179220E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_2EAB3B3BF179220E)));
    }

    // key 0x2F15A57657F46419
    const TypeOf_Key_2F15A57657F46419 &Key_2F15A57657F46419() const
    {
        const TypeOf_Key_2F15A57657F46419 *value = static_cast<const TypeOf_Key_2F15A57657F46419 *>(GetAttributePointer(0x2F15A57657F46419ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_2F15A57657F46419 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_2F15A57657F46419)));
    }

    // key 0x35B79DF4BE6AE58E
    const TypeOf_Key_35B79DF4BE6AE58E &Key_35B79DF4BE6AE58E() const
    {
        const TypeOf_Key_35B79DF4BE6AE58E *value = static_cast<const TypeOf_Key_35B79DF4BE6AE58E *>(GetAttributePointer(0x35B79DF4BE6AE58Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_35B79DF4BE6AE58E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_35B79DF4BE6AE58E)));
    }

    // key 0x39A46D66ECDCF93F
    const TypeOf_Key_39A46D66ECDCF93F &Key_39A46D66ECDCF93F() const
    {
        const TypeOf_Key_39A46D66ECDCF93F *value = static_cast<const TypeOf_Key_39A46D66ECDCF93F *>(GetAttributePointer(0x39A46D66ECDCF93Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_39A46D66ECDCF93F *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_39A46D66ECDCF93F)));
    }

    // key 0x3A0C4D3D4E2E3A33
    const TypeOf_Key_3A0C4D3D4E2E3A33 &Key_3A0C4D3D4E2E3A33() const
    {
        const TypeOf_Key_3A0C4D3D4E2E3A33 *value = static_cast<const TypeOf_Key_3A0C4D3D4E2E3A33 *>(GetAttributePointer(0x3A0C4D3D4E2E3A33ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_3A0C4D3D4E2E3A33 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_3A0C4D3D4E2E3A33)));
    }

    // key 0x3ACFF1FA0DD42376
    const TypeOf_Key_3ACFF1FA0DD42376 &Key_3ACFF1FA0DD42376() const
    {
        const TypeOf_Key_3ACFF1FA0DD42376 *value = static_cast<const TypeOf_Key_3ACFF1FA0DD42376 *>(GetAttributePointer(0x3ACFF1FA0DD42376ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_3ACFF1FA0DD42376 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_3ACFF1FA0DD42376)));
    }

    // key 0x3BBE87D4AD063373
    const TypeOf_Key_3BBE87D4AD063373 &Key_3BBE87D4AD063373() const
    {
        const TypeOf_Key_3BBE87D4AD063373 *value = static_cast<const TypeOf_Key_3BBE87D4AD063373 *>(GetAttributePointer(0x3BBE87D4AD063373ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_3BBE87D4AD063373 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_3BBE87D4AD063373)));
    }

    // key 0x3F813DF06ED7C14D
    const TypeOf_Key_3F813DF06ED7C14D &Key_3F813DF06ED7C14D() const
    {
        const TypeOf_Key_3F813DF06ED7C14D *value = static_cast<const TypeOf_Key_3F813DF06ED7C14D *>(GetAttributePointer(0x3F813DF06ED7C14Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_3F813DF06ED7C14D *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_3F813DF06ED7C14D)));
    }

    // key 0x4C9EA044EBE2FDF1
    const TypeOf_Key_4C9EA044EBE2FDF1 &Key_4C9EA044EBE2FDF1() const
    {
        const TypeOf_Key_4C9EA044EBE2FDF1 *value = static_cast<const TypeOf_Key_4C9EA044EBE2FDF1 *>(GetAttributePointer(0x4C9EA044EBE2FDF1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_4C9EA044EBE2FDF1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_4C9EA044EBE2FDF1)));
    }

    // key 0x530A7EFC33046E1E
    const TypeOf_Key_530A7EFC33046E1E &Key_530A7EFC33046E1E() const
    {
        const TypeOf_Key_530A7EFC33046E1E *value = static_cast<const TypeOf_Key_530A7EFC33046E1E *>(GetAttributePointer(0x530A7EFC33046E1Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_530A7EFC33046E1E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_530A7EFC33046E1E)));
    }

    // key 0x64262DACFE5A8566
    const TypeOf_Key_64262DACFE5A8566 &Key_64262DACFE5A8566() const
    {
        const TypeOf_Key_64262DACFE5A8566 *value = static_cast<const TypeOf_Key_64262DACFE5A8566 *>(GetAttributePointer(0x64262DACFE5A8566ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_64262DACFE5A8566 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_64262DACFE5A8566)));
    }

    // key 0x64C5D1568CC230C7
    const TypeOf_Key_64C5D1568CC230C7 &Key_64C5D1568CC230C7() const
    {
        const TypeOf_Key_64C5D1568CC230C7 *value = static_cast<const TypeOf_Key_64C5D1568CC230C7 *>(GetAttributePointer(0x64C5D1568CC230C7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_64C5D1568CC230C7 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_64C5D1568CC230C7)));
    }

    // key 0x67717E2388A836ED
    const TypeOf_Key_67717E2388A836ED &Key_67717E2388A836ED() const
    {
        const TypeOf_Key_67717E2388A836ED *value = static_cast<const TypeOf_Key_67717E2388A836ED *>(GetAttributePointer(0x67717E2388A836EDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_67717E2388A836ED *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_67717E2388A836ED)));
    }

    // key 0x6B61C043E53C44CB
    const TypeOf_Key_6B61C043E53C44CB &Key_6B61C043E53C44CB() const
    {
        const TypeOf_Key_6B61C043E53C44CB *value = static_cast<const TypeOf_Key_6B61C043E53C44CB *>(GetAttributePointer(0x6B61C043E53C44CBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_6B61C043E53C44CB *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_6B61C043E53C44CB)));
    }

    // key 0x72E9E3D5F10BC458
    const TypeOf_Key_72E9E3D5F10BC458 &Key_72E9E3D5F10BC458() const
    {
        const TypeOf_Key_72E9E3D5F10BC458 *value = static_cast<const TypeOf_Key_72E9E3D5F10BC458 *>(GetAttributePointer(0x72E9E3D5F10BC458ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_72E9E3D5F10BC458 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_72E9E3D5F10BC458)));
    }

    // key 0x834C9CF19DCDF2E9
    const TypeOf_Key_834C9CF19DCDF2E9 &Key_834C9CF19DCDF2E9() const
    {
        const TypeOf_Key_834C9CF19DCDF2E9 *value = static_cast<const TypeOf_Key_834C9CF19DCDF2E9 *>(GetAttributePointer(0x834C9CF19DCDF2E9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_834C9CF19DCDF2E9 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_834C9CF19DCDF2E9)));
    }

    // key 0x84DC3A5AC20F8BAB
    const TypeOf_Key_84DC3A5AC20F8BAB &Key_84DC3A5AC20F8BAB() const
    {
        const TypeOf_Key_84DC3A5AC20F8BAB *value = static_cast<const TypeOf_Key_84DC3A5AC20F8BAB *>(GetAttributePointer(0x84DC3A5AC20F8BABull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_84DC3A5AC20F8BAB *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_84DC3A5AC20F8BAB)));
    }

    // key 0x8555FF5F7BBC9A91
    const TypeOf_Key_8555FF5F7BBC9A91 &Key_8555FF5F7BBC9A91() const
    {
        const TypeOf_Key_8555FF5F7BBC9A91 *value = static_cast<const TypeOf_Key_8555FF5F7BBC9A91 *>(GetAttributePointer(0x8555FF5F7BBC9A91ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_8555FF5F7BBC9A91 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_8555FF5F7BBC9A91)));
    }

    // key 0x867E209ACD37725B
    const TypeOf_Key_867E209ACD37725B &Key_867E209ACD37725B() const
    {
        const TypeOf_Key_867E209ACD37725B *value = static_cast<const TypeOf_Key_867E209ACD37725B *>(GetAttributePointer(0x867E209ACD37725Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_867E209ACD37725B *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_867E209ACD37725B)));
    }

    // key 0x87826DD0C10EF899
    const TypeOf_Key_87826DD0C10EF899 &Key_87826DD0C10EF899() const
    {
        const TypeOf_Key_87826DD0C10EF899 *value = static_cast<const TypeOf_Key_87826DD0C10EF899 *>(GetAttributePointer(0x87826DD0C10EF899ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_87826DD0C10EF899 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_87826DD0C10EF899)));
    }

    // key 0x8B4D0DCD88C69351
    const TypeOf_Key_8B4D0DCD88C69351 &Key_8B4D0DCD88C69351() const
    {
        const TypeOf_Key_8B4D0DCD88C69351 *value = static_cast<const TypeOf_Key_8B4D0DCD88C69351 *>(GetAttributePointer(0x8B4D0DCD88C69351ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_8B4D0DCD88C69351 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_8B4D0DCD88C69351)));
    }

    // key 0x8EFD80E6E75E6030
    const TypeOf_Key_8EFD80E6E75E6030 &Key_8EFD80E6E75E6030() const
    {
        const TypeOf_Key_8EFD80E6E75E6030 *value = static_cast<const TypeOf_Key_8EFD80E6E75E6030 *>(GetAttributePointer(0x8EFD80E6E75E6030ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_8EFD80E6E75E6030 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_8EFD80E6E75E6030)));
    }

    // key 0x9B5CC5F718BB378C
    const TypeOf_Key_9B5CC5F718BB378C &Key_9B5CC5F718BB378C() const
    {
        const TypeOf_Key_9B5CC5F718BB378C *value = static_cast<const TypeOf_Key_9B5CC5F718BB378C *>(GetAttributePointer(0x9B5CC5F718BB378Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_9B5CC5F718BB378C *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_9B5CC5F718BB378C)));
    }

    // key 0x9D6D2863CFE908C4
    const TypeOf_Key_9D6D2863CFE908C4 &Key_9D6D2863CFE908C4() const
    {
        const TypeOf_Key_9D6D2863CFE908C4 *value = static_cast<const TypeOf_Key_9D6D2863CFE908C4 *>(GetAttributePointer(0x9D6D2863CFE908C4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_9D6D2863CFE908C4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_9D6D2863CFE908C4)));
    }

    // key 0xA12258EB71B6937A
    const TypeOf_Key_A12258EB71B6937A &Key_A12258EB71B6937A() const
    {
        const TypeOf_Key_A12258EB71B6937A *value = static_cast<const TypeOf_Key_A12258EB71B6937A *>(GetAttributePointer(0xA12258EB71B6937Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A12258EB71B6937A *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A12258EB71B6937A)));
    }

    // key 0xA1EF70EAF73E5EF7
    const TypeOf_Key_A1EF70EAF73E5EF7 &Key_A1EF70EAF73E5EF7() const
    {
        const TypeOf_Key_A1EF70EAF73E5EF7 *value = static_cast<const TypeOf_Key_A1EF70EAF73E5EF7 *>(GetAttributePointer(0xA1EF70EAF73E5EF7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A1EF70EAF73E5EF7 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A1EF70EAF73E5EF7)));
    }

    // key 0xA252ECF250ABC01D
    const TypeOf_Key_A252ECF250ABC01D &Key_A252ECF250ABC01D() const
    {
        const TypeOf_Key_A252ECF250ABC01D *value = static_cast<const TypeOf_Key_A252ECF250ABC01D *>(GetAttributePointer(0xA252ECF250ABC01Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A252ECF250ABC01D *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A252ECF250ABC01D)));
    }

    // key 0xA41C276785312BBC
    const TypeOf_Key_A41C276785312BBC &Key_A41C276785312BBC() const
    {
        const TypeOf_Key_A41C276785312BBC *value = static_cast<const TypeOf_Key_A41C276785312BBC *>(GetAttributePointer(0xA41C276785312BBCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A41C276785312BBC *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A41C276785312BBC)));
    }

    // key 0xA925081B59FD4279
    const TypeOf_Key_A925081B59FD4279 &Key_A925081B59FD4279() const
    {
        const TypeOf_Key_A925081B59FD4279 *value = static_cast<const TypeOf_Key_A925081B59FD4279 *>(GetAttributePointer(0xA925081B59FD4279ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A925081B59FD4279 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A925081B59FD4279)));
    }

    // key 0xAB20E146838D7C78
    const TypeOf_Key_AB20E146838D7C78 &Key_AB20E146838D7C78() const
    {
        const TypeOf_Key_AB20E146838D7C78 *value = static_cast<const TypeOf_Key_AB20E146838D7C78 *>(GetAttributePointer(0xAB20E146838D7C78ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_AB20E146838D7C78 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_AB20E146838D7C78)));
    }

    // key 0xB17DB39AB5D8E2A9
    const TypeOf_Key_B17DB39AB5D8E2A9 &Key_B17DB39AB5D8E2A9() const
    {
        const TypeOf_Key_B17DB39AB5D8E2A9 *value = static_cast<const TypeOf_Key_B17DB39AB5D8E2A9 *>(GetAttributePointer(0xB17DB39AB5D8E2A9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_B17DB39AB5D8E2A9 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_B17DB39AB5D8E2A9)));
    }

    // key 0xB4B42D9375194F70
    const TypeOf_Key_B4B42D9375194F70 &Key_B4B42D9375194F70() const
    {
        const TypeOf_Key_B4B42D9375194F70 *value = static_cast<const TypeOf_Key_B4B42D9375194F70 *>(GetAttributePointer(0xB4B42D9375194F70ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_B4B42D9375194F70 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_B4B42D9375194F70)));
    }

    // key 0xB7E93C9B41D3623E
    const TypeOf_Key_B7E93C9B41D3623E &Key_B7E93C9B41D3623E() const
    {
        const TypeOf_Key_B7E93C9B41D3623E *value = static_cast<const TypeOf_Key_B7E93C9B41D3623E *>(GetAttributePointer(0xB7E93C9B41D3623Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_B7E93C9B41D3623E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_B7E93C9B41D3623E)));
    }

    // key 0xB99012740033005F
    const TypeOf_Key_B99012740033005F &Key_B99012740033005F() const
    {
        const TypeOf_Key_B99012740033005F *value = static_cast<const TypeOf_Key_B99012740033005F *>(GetAttributePointer(0xB99012740033005Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_B99012740033005F *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_B99012740033005F)));
    }

    // key 0xBAA1E01CC885DDB8
    const TypeOf_Key_BAA1E01CC885DDB8 &Key_BAA1E01CC885DDB8() const
    {
        const TypeOf_Key_BAA1E01CC885DDB8 *value = static_cast<const TypeOf_Key_BAA1E01CC885DDB8 *>(GetAttributePointer(0xBAA1E01CC885DDB8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_BAA1E01CC885DDB8 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_BAA1E01CC885DDB8)));
    }

    // key 0xBD7CC72EED7A1F8E
    const TypeOf_Key_BD7CC72EED7A1F8E &Key_BD7CC72EED7A1F8E() const
    {
        const TypeOf_Key_BD7CC72EED7A1F8E *value = static_cast<const TypeOf_Key_BD7CC72EED7A1F8E *>(GetAttributePointer(0xBD7CC72EED7A1F8Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_BD7CC72EED7A1F8E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_BD7CC72EED7A1F8E)));
    }

    // key 0xC73B4B7C3E75036A
    const TypeOf_Key_C73B4B7C3E75036A &Key_C73B4B7C3E75036A() const
    {
        const TypeOf_Key_C73B4B7C3E75036A *value = static_cast<const TypeOf_Key_C73B4B7C3E75036A *>(GetAttributePointer(0xC73B4B7C3E75036Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_C73B4B7C3E75036A *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_C73B4B7C3E75036A)));
    }

    // key 0xC7474D8E4FF92CD3
    const TypeOf_Key_C7474D8E4FF92CD3 &Key_C7474D8E4FF92CD3() const
    {
        const TypeOf_Key_C7474D8E4FF92CD3 *value = static_cast<const TypeOf_Key_C7474D8E4FF92CD3 *>(GetAttributePointer(0xC7474D8E4FF92CD3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_C7474D8E4FF92CD3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_C7474D8E4FF92CD3)));
    }

    // key 0xCA06A5910C60AB99
    const TypeOf_Key_CA06A5910C60AB99 &Key_CA06A5910C60AB99() const
    {
        const TypeOf_Key_CA06A5910C60AB99 *value = static_cast<const TypeOf_Key_CA06A5910C60AB99 *>(GetAttributePointer(0xCA06A5910C60AB99ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_CA06A5910C60AB99 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_CA06A5910C60AB99)));
    }

    // key 0xCE7AE03E0CCC6177
    const TypeOf_Key_CE7AE03E0CCC6177 &Key_CE7AE03E0CCC6177() const
    {
        const TypeOf_Key_CE7AE03E0CCC6177 *value = static_cast<const TypeOf_Key_CE7AE03E0CCC6177 *>(GetAttributePointer(0xCE7AE03E0CCC6177ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_CE7AE03E0CCC6177 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_CE7AE03E0CCC6177)));
    }

    // key 0xD1A8520741975DFD
    const TypeOf_Key_D1A8520741975DFD &Key_D1A8520741975DFD() const
    {
        const TypeOf_Key_D1A8520741975DFD *value = static_cast<const TypeOf_Key_D1A8520741975DFD *>(GetAttributePointer(0xD1A8520741975DFDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_D1A8520741975DFD *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_D1A8520741975DFD)));
    }

    // key 0xE327E0FE1D34B2C9
    const TypeOf_Key_E327E0FE1D34B2C9 &Key_E327E0FE1D34B2C9() const
    {
        const TypeOf_Key_E327E0FE1D34B2C9 *value = static_cast<const TypeOf_Key_E327E0FE1D34B2C9 *>(GetAttributePointer(0xE327E0FE1D34B2C9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_E327E0FE1D34B2C9 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_E327E0FE1D34B2C9)));
    }

    // key 0xE420F7DD48E01E0E
    const TypeOf_Key_E420F7DD48E01E0E &Key_E420F7DD48E01E0E() const
    {
        const TypeOf_Key_E420F7DD48E01E0E *value = static_cast<const TypeOf_Key_E420F7DD48E01E0E *>(GetAttributePointer(0xE420F7DD48E01E0Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_E420F7DD48E01E0E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_E420F7DD48E01E0E)));
    }

    // key 0xE54D0A9085D6C27B
    const TypeOf_Key_E54D0A9085D6C27B &Key_E54D0A9085D6C27B() const
    {
        const TypeOf_Key_E54D0A9085D6C27B *value = static_cast<const TypeOf_Key_E54D0A9085D6C27B *>(GetAttributePointer(0xE54D0A9085D6C27Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_E54D0A9085D6C27B *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_E54D0A9085D6C27B)));
    }

    // key 0xE82237E2D18B5C5F
    const TypeOf_Key_E82237E2D18B5C5F &Key_E82237E2D18B5C5F() const
    {
        const TypeOf_Key_E82237E2D18B5C5F *value = static_cast<const TypeOf_Key_E82237E2D18B5C5F *>(GetAttributePointer(0xE82237E2D18B5C5Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_E82237E2D18B5C5F *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_E82237E2D18B5C5F)));
    }

    // key 0xE939BD390E23B51D
    const TypeOf_Key_E939BD390E23B51D &Key_E939BD390E23B51D() const
    {
        const TypeOf_Key_E939BD390E23B51D *value = static_cast<const TypeOf_Key_E939BD390E23B51D *>(GetAttributePointer(0xE939BD390E23B51Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_E939BD390E23B51D *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_E939BD390E23B51D)));
    }

    // key 0xEC3399A49055DD8D
    const TypeOf_Key_EC3399A49055DD8D &Key_EC3399A49055DD8D() const
    {
        const TypeOf_Key_EC3399A49055DD8D *value = static_cast<const TypeOf_Key_EC3399A49055DD8D *>(GetAttributePointer(0xEC3399A49055DD8Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_EC3399A49055DD8D *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_EC3399A49055DD8D)));
    }

    // key 0xF0292A62D280EB40
    const TypeOf_Key_F0292A62D280EB40 &Key_F0292A62D280EB40() const
    {
        const TypeOf_Key_F0292A62D280EB40 *value = static_cast<const TypeOf_Key_F0292A62D280EB40 *>(GetAttributePointer(0xF0292A62D280EB40ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_F0292A62D280EB40 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_F0292A62D280EB40)));
    }

    // key 0xF8DC5242ECDD251E
    const TypeOf_Key_F8DC5242ECDD251E &Key_F8DC5242ECDD251E() const
    {
        const TypeOf_Key_F8DC5242ECDD251E *value = static_cast<const TypeOf_Key_F8DC5242ECDD251E *>(GetAttributePointer(0xF8DC5242ECDD251Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_F8DC5242ECDD251E *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_F8DC5242ECDD251E)));
    }

    // key 0xFED89B4D0E22EE7F
    const TypeOf_Key_FED89B4D0E22EE7F &Key_FED89B4D0E22EE7F() const
    {
        const TypeOf_Key_FED89B4D0E22EE7F *value = static_cast<const TypeOf_Key_FED89B4D0E22EE7F *>(GetAttributePointer(0xFED89B4D0E22EE7Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_FED89B4D0E22EE7F *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_FED89B4D0E22EE7F)));
    }

    // key 0x62A2E64238934734, array (max 3)
    const TypeOf_LWFootStepVolumes &LWFootStepVolumes(unsigned int index) const
    {
        const TypeOf_LWFootStepVolumes *value = static_cast<const TypeOf_LWFootStepVolumes *>(GetAttributePointer(0x62A2E64238934734ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LWFootStepVolumes *>(Attrib::DefaultDataArea(sizeof(TypeOf_LWFootStepVolumes)));
    }

    unsigned int Num_LWFootStepVolumes() const
    {
        return Get(0x62A2E64238934734ull).GetLength();
    }

    // key 0x880C82E8EF647EC4, array (max 16)
    const TypeOf_MaxRollingSpeed &MaxRollingSpeed(unsigned int index) const
    {
        const TypeOf_MaxRollingSpeed *value = static_cast<const TypeOf_MaxRollingSpeed *>(GetAttributePointer(0x880C82E8EF647EC4ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxRollingSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxRollingSpeed)));
    }

    unsigned int Num_MaxRollingSpeed() const
    {
        return Get(0x880C82E8EF647EC4ull).GetLength();
    }

    // key 0x4890392C91829954
    const TypeOf_MaxSpeed &MaxSpeed() const
    {
        const TypeOf_MaxSpeed *value = static_cast<const TypeOf_MaxSpeed *>(GetAttributePointer(0x4890392C91829954ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSpeed)));
    }

    // key 0x1494BB20854C155C
    const TypeOf_MaxValueX &MaxValueX() const
    {
        const TypeOf_MaxValueX *value = static_cast<const TypeOf_MaxValueX *>(GetAttributePointer(0x1494BB20854C155Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxValueX *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxValueX)));
    }

    // key 0x02D39586635FB1A3
    const TypeOf_MaxValueY &MaxValueY() const
    {
        const TypeOf_MaxValueY *value = static_cast<const TypeOf_MaxValueY *>(GetAttributePointer(0x02D39586635FB1A3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxValueY *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxValueY)));
    }

    // key 0x8EDBACCBA6FE46AD
    const TypeOf_MaxValueZ &MaxValueZ() const
    {
        const TypeOf_MaxValueZ *value = static_cast<const TypeOf_MaxValueZ *>(GetAttributePointer(0x8EDBACCBA6FE46ADull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxValueZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxValueZ)));
    }

    // key 0x5789355ED71A35F2
    const TypeOf_Max_Music_VU_Change_Per_Frame &Max_Music_VU_Change_Per_Frame() const
    {
        const TypeOf_Max_Music_VU_Change_Per_Frame *value = static_cast<const TypeOf_Max_Music_VU_Change_Per_Frame *>(GetAttributePointer(0x5789355ED71A35F2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Music_VU_Change_Per_Frame *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Music_VU_Change_Per_Frame)));
    }

    // key 0xEAA1E0298B6AC1B8
    const TypeOf_Max_Speech_VU_Change_Per_Frame &Max_Speech_VU_Change_Per_Frame() const
    {
        const TypeOf_Max_Speech_VU_Change_Per_Frame *value = static_cast<const TypeOf_Max_Speech_VU_Change_Per_Frame *>(GetAttributePointer(0xEAA1E0298B6AC1B8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Speech_VU_Change_Per_Frame *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Speech_VU_Change_Per_Frame)));
    }

    // key 0xCA945189654051D3, array (max 65535)
    const TypeOf_Metal_Splice_Tuning &Metal_Splice_Tuning(unsigned int index) const
    {
        const TypeOf_Metal_Splice_Tuning *value = static_cast<const TypeOf_Metal_Splice_Tuning *>(GetAttributePointer(0xCA945189654051D3ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Metal_Splice_Tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_Metal_Splice_Tuning)));
    }

    unsigned int Num_Metal_Splice_Tuning() const
    {
        return Get(0xCA945189654051D3ull).GetLength();
    }

    // key 0x5C73CF6A0D50C8D8
    const TypeOf_MinInputX &MinInputX() const
    {
        const TypeOf_MinInputX *value = static_cast<const TypeOf_MinInputX *>(GetAttributePointer(0x5C73CF6A0D50C8D8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinInputX *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinInputX)));
    }

    // key 0xEE157886DE5D3C97
    const TypeOf_MinInputY &MinInputY() const
    {
        const TypeOf_MinInputY *value = static_cast<const TypeOf_MinInputY *>(GetAttributePointer(0xEE157886DE5D3C97ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinInputY *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinInputY)));
    }

    // key 0x9A0316625B63CD99
    const TypeOf_MinInputZ &MinInputZ() const
    {
        const TypeOf_MinInputZ *value = static_cast<const TypeOf_MinInputZ *>(GetAttributePointer(0x9A0316625B63CD99ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinInputZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinInputZ)));
    }

    // key 0x778205B5D178A261
    const TypeOf_Music_VU_Mult &Music_VU_Mult() const
    {
        const TypeOf_Music_VU_Mult *value = static_cast<const TypeOf_Music_VU_Mult *>(GetAttributePointer(0x778205B5D178A261ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Music_VU_Mult *>(Attrib::DefaultDataArea(sizeof(TypeOf_Music_VU_Mult)));
    }

    // key 0xCB85086FA8B931A1
    const TypeOf_Notch_Frequency_Wheels_Away &Notch_Frequency_Wheels_Away() const
    {
        const TypeOf_Notch_Frequency_Wheels_Away *value = static_cast<const TypeOf_Notch_Frequency_Wheels_Away *>(GetAttributePointer(0xCB85086FA8B931A1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Notch_Frequency_Wheels_Away *>(Attrib::DefaultDataArea(sizeof(TypeOf_Notch_Frequency_Wheels_Away)));
    }

    // key 0x5DDF8C07AC1D35C4
    const TypeOf_Notch_Frequency_Wheels_Toward &Notch_Frequency_Wheels_Toward() const
    {
        const TypeOf_Notch_Frequency_Wheels_Toward *value = static_cast<const TypeOf_Notch_Frequency_Wheels_Toward *>(GetAttributePointer(0x5DDF8C07AC1D35C4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Notch_Frequency_Wheels_Toward *>(Attrib::DefaultDataArea(sizeof(TypeOf_Notch_Frequency_Wheels_Toward)));
    }

    // key 0x3EC2F1716EF20A56
    const TypeOf_Notch_Gain &Notch_Gain() const
    {
        const TypeOf_Notch_Gain *value = static_cast<const TypeOf_Notch_Gain *>(GetAttributePointer(0x3EC2F1716EF20A56ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Notch_Gain *>(Attrib::DefaultDataArea(sizeof(TypeOf_Notch_Gain)));
    }

    // key 0xCF8F01B573765924
    const TypeOf_Notch_Q &Notch_Q() const
    {
        const TypeOf_Notch_Q *value = static_cast<const TypeOf_Notch_Q *>(GetAttributePointer(0xCF8F01B573765924ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Notch_Q *>(Attrib::DefaultDataArea(sizeof(TypeOf_Notch_Q)));
    }

    // key 0x236311604A3C1FB5
    const TypeOf_OffBoardAngularFootSpeedConversion &OffBoardAngularFootSpeedConversion() const
    {
        const TypeOf_OffBoardAngularFootSpeedConversion *value = static_cast<const TypeOf_OffBoardAngularFootSpeedConversion *>(GetAttributePointer(0x236311604A3C1FB5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OffBoardAngularFootSpeedConversion *>(Attrib::DefaultDataArea(sizeof(TypeOf_OffBoardAngularFootSpeedConversion)));
    }

    // key 0xCF844597AB96EAF8
    const TypeOf_OffBoardFootSpeedConversion &OffBoardFootSpeedConversion() const
    {
        const TypeOf_OffBoardFootSpeedConversion *value = static_cast<const TypeOf_OffBoardFootSpeedConversion *>(GetAttributePointer(0xCF844597AB96EAF8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OffBoardFootSpeedConversion *>(Attrib::DefaultDataArea(sizeof(TypeOf_OffBoardFootSpeedConversion)));
    }

    // key 0xC3CD069BB1B16B58
    const TypeOf_OffBoardPlayerSpeedConversion &OffBoardPlayerSpeedConversion() const
    {
        const TypeOf_OffBoardPlayerSpeedConversion *value = static_cast<const TypeOf_OffBoardPlayerSpeedConversion *>(GetAttributePointer(0xC3CD069BB1B16B58ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OffBoardPlayerSpeedConversion *>(Attrib::DefaultDataArea(sizeof(TypeOf_OffBoardPlayerSpeedConversion)));
    }

    // key 0x636464FBAD0D71A3, array (max 6)
    const TypeOf_OffBoardVolumes &OffBoardVolumes(unsigned int index) const
    {
        const TypeOf_OffBoardVolumes *value = static_cast<const TypeOf_OffBoardVolumes *>(GetAttributePointer(0x636464FBAD0D71A3ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OffBoardVolumes *>(Attrib::DefaultDataArea(sizeof(TypeOf_OffBoardVolumes)));
    }

    unsigned int Num_OffBoardVolumes() const
    {
        return Get(0x636464FBAD0D71A3ull).GetLength();
    }

    // key 0x90B47430C4ED2CCC
    const TypeOf_PedestrianSpeedConversion &PedestrianSpeedConversion() const
    {
        const TypeOf_PedestrianSpeedConversion *value = static_cast<const TypeOf_PedestrianSpeedConversion *>(GetAttributePointer(0x90B47430C4ED2CCCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PedestrianSpeedConversion *>(Attrib::DefaultDataArea(sizeof(TypeOf_PedestrianSpeedConversion)));
    }

    // key 0xFEA50103D9637FAA
    const TypeOf_Pedestrian_UpDownTolerance &Pedestrian_UpDownTolerance() const
    {
        const TypeOf_Pedestrian_UpDownTolerance *value = static_cast<const TypeOf_Pedestrian_UpDownTolerance *>(GetAttributePointer(0xFEA50103D9637FAAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Pedestrian_UpDownTolerance *>(Attrib::DefaultDataArea(sizeof(TypeOf_Pedestrian_UpDownTolerance)));
    }

    // key 0x7C44AE016D99A9EE
    const TypeOf_Rockstar_Level_Max_Decrease_Second &Rockstar_Level_Max_Decrease_Second() const
    {
        const TypeOf_Rockstar_Level_Max_Decrease_Second *value = static_cast<const TypeOf_Rockstar_Level_Max_Decrease_Second *>(GetAttributePointer(0x7C44AE016D99A9EEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Rockstar_Level_Max_Decrease_Second *>(Attrib::DefaultDataArea(sizeof(TypeOf_Rockstar_Level_Max_Decrease_Second)));
    }

    // key 0x1666A4A45EC309AE
    const TypeOf_Rockstar_Level_Max_Increase_Second &Rockstar_Level_Max_Increase_Second() const
    {
        const TypeOf_Rockstar_Level_Max_Increase_Second *value = static_cast<const TypeOf_Rockstar_Level_Max_Increase_Second *>(GetAttributePointer(0x1666A4A45EC309AEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Rockstar_Level_Max_Increase_Second *>(Attrib::DefaultDataArea(sizeof(TypeOf_Rockstar_Level_Max_Increase_Second)));
    }

    // key 0xE7759E1A690900F2
    const TypeOf_Shelf_Frequency &Shelf_Frequency() const
    {
        const TypeOf_Shelf_Frequency *value = static_cast<const TypeOf_Shelf_Frequency *>(GetAttributePointer(0xE7759E1A690900F2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Shelf_Frequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_Shelf_Frequency)));
    }

    // key 0x28F57A87418A5CF3
    const TypeOf_Shelf_Gain_Wheels_Away &Shelf_Gain_Wheels_Away() const
    {
        const TypeOf_Shelf_Gain_Wheels_Away *value = static_cast<const TypeOf_Shelf_Gain_Wheels_Away *>(GetAttributePointer(0x28F57A87418A5CF3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Shelf_Gain_Wheels_Away *>(Attrib::DefaultDataArea(sizeof(TypeOf_Shelf_Gain_Wheels_Away)));
    }

    // key 0x23B41479F58EFF7F
    const TypeOf_Shelf_Gain_Wheels_Toward &Shelf_Gain_Wheels_Toward() const
    {
        const TypeOf_Shelf_Gain_Wheels_Toward *value = static_cast<const TypeOf_Shelf_Gain_Wheels_Toward *>(GetAttributePointer(0x23B41479F58EFF7Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Shelf_Gain_Wheels_Toward *>(Attrib::DefaultDataArea(sizeof(TypeOf_Shelf_Gain_Wheels_Toward)));
    }

    // key 0x9358382E1EFEB068
    const TypeOf_Speech_VU_Mult &Speech_VU_Mult() const
    {
        const TypeOf_Speech_VU_Mult *value = static_cast<const TypeOf_Speech_VU_Mult *>(GetAttributePointer(0x9358382E1EFEB068ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Speech_VU_Mult *>(Attrib::DefaultDataArea(sizeof(TypeOf_Speech_VU_Mult)));
    }

    // key 0x8C1FC659C9998C69
    const TypeOf_Temp_DynamicObject_Type &Temp_DynamicObject_Type() const
    {
        const TypeOf_Temp_DynamicObject_Type *value = static_cast<const TypeOf_Temp_DynamicObject_Type *>(GetAttributePointer(0x8C1FC659C9998C69ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Temp_DynamicObject_Type *>(Attrib::DefaultDataArea(sizeof(TypeOf_Temp_DynamicObject_Type)));
    }

    // key 0xB601DFAB3AF7DE66
    const TypeOf_Times_OneFive_Fun &Times_OneFive_Fun() const
    {
        const TypeOf_Times_OneFive_Fun *value = static_cast<const TypeOf_Times_OneFive_Fun *>(GetAttributePointer(0xB601DFAB3AF7DE66ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Times_OneFive_Fun *>(Attrib::DefaultDataArea(sizeof(TypeOf_Times_OneFive_Fun)));
    }

    // key 0x6EE4718F1A7EB772
    const TypeOf_Times_OneFive_Rockstar_Level &Times_OneFive_Rockstar_Level() const
    {
        const TypeOf_Times_OneFive_Rockstar_Level *value = static_cast<const TypeOf_Times_OneFive_Rockstar_Level *>(GetAttributePointer(0x6EE4718F1A7EB772ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Times_OneFive_Rockstar_Level *>(Attrib::DefaultDataArea(sizeof(TypeOf_Times_OneFive_Rockstar_Level)));
    }

    // key 0x36F8D12486A929D1
    const TypeOf_Times_Three_Fun &Times_Three_Fun() const
    {
        const TypeOf_Times_Three_Fun *value = static_cast<const TypeOf_Times_Three_Fun *>(GetAttributePointer(0x36F8D12486A929D1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Times_Three_Fun *>(Attrib::DefaultDataArea(sizeof(TypeOf_Times_Three_Fun)));
    }

    // key 0xA6AA0C534DEA29E7
    const TypeOf_Times_Three_Rockstar_Level &Times_Three_Rockstar_Level() const
    {
        const TypeOf_Times_Three_Rockstar_Level *value = static_cast<const TypeOf_Times_Three_Rockstar_Level *>(GetAttributePointer(0xA6AA0C534DEA29E7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Times_Three_Rockstar_Level *>(Attrib::DefaultDataArea(sizeof(TypeOf_Times_Three_Rockstar_Level)));
    }

    // key 0x08441EA8E8019665
    const TypeOf_Times_Two_Fun &Times_Two_Fun() const
    {
        const TypeOf_Times_Two_Fun *value = static_cast<const TypeOf_Times_Two_Fun *>(GetAttributePointer(0x08441EA8E8019665ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Times_Two_Fun *>(Attrib::DefaultDataArea(sizeof(TypeOf_Times_Two_Fun)));
    }

    // key 0x50F6520E2DD3D54C
    const TypeOf_Times_Two_Rockstar_Level &Times_Two_Rockstar_Level() const
    {
        const TypeOf_Times_Two_Rockstar_Level *value = static_cast<const TypeOf_Times_Two_Rockstar_Level *>(GetAttributePointer(0x50F6520E2DD3D54Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Times_Two_Rockstar_Level *>(Attrib::DefaultDataArea(sizeof(TypeOf_Times_Two_Rockstar_Level)));
    }

    // key 0xB565D4D763128252
    const TypeOf_TrickVol &TrickVol() const
    {
        const TypeOf_TrickVol *value = static_cast<const TypeOf_TrickVol *>(GetAttributePointer(0xB565D4D763128252ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TrickVol *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrickVol)));
    }

    // key 0x56D931D202881C2D
    const TypeOf_WheelSlideMaxSpeed &WheelSlideMaxSpeed() const
    {
        const TypeOf_WheelSlideMaxSpeed *value = static_cast<const TypeOf_WheelSlideMaxSpeed *>(GetAttributePointer(0x56D931D202881C2Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WheelSlideMaxSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_WheelSlideMaxSpeed)));
    }

    // key 0xE6C3FFE8AA70F944
    const TypeOf_WheelSlideSpeedThreshold &WheelSlideSpeedThreshold() const
    {
        const TypeOf_WheelSlideSpeedThreshold *value = static_cast<const TypeOf_WheelSlideSpeedThreshold *>(GetAttributePointer(0xE6C3FFE8AA70F944ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WheelSlideSpeedThreshold *>(Attrib::DefaultDataArea(sizeof(TypeOf_WheelSlideSpeedThreshold)));
    }

    // key 0x51BAD6E2DB03B4AE
    const TypeOf_debug_ambience &debug_ambience() const
    {
        const TypeOf_debug_ambience *value = static_cast<const TypeOf_debug_ambience *>(GetAttributePointer(0x51BAD6E2DB03B4AEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_debug_ambience *>(Attrib::DefaultDataArea(sizeof(TypeOf_debug_ambience)));
    }

    // key 0xF811103F09B27308
    const TypeOf_hom_arm_l1_priority_tuning &hom_arm_l1_priority_tuning() const
    {
        const TypeOf_hom_arm_l1_priority_tuning *value = static_cast<const TypeOf_hom_arm_l1_priority_tuning *>(GetAttributePointer(0xF811103F09B27308ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_arm_l1_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_arm_l1_priority_tuning)));
    }

    // key 0x57FAFA6B30072EFD
    const TypeOf_hom_arm_l3_priority_tuning &hom_arm_l3_priority_tuning() const
    {
        const TypeOf_hom_arm_l3_priority_tuning *value = static_cast<const TypeOf_hom_arm_l3_priority_tuning *>(GetAttributePointer(0x57FAFA6B30072EFDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_arm_l3_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_arm_l3_priority_tuning)));
    }

    // key 0xFF951BDC7A5B74C5
    const TypeOf_hom_arm_l4_priority_tuning &hom_arm_l4_priority_tuning() const
    {
        const TypeOf_hom_arm_l4_priority_tuning *value = static_cast<const TypeOf_hom_arm_l4_priority_tuning *>(GetAttributePointer(0xFF951BDC7A5B74C5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_arm_l4_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_arm_l4_priority_tuning)));
    }

    // key 0xFD71320DC465809D
    const TypeOf_hom_foot_l1_priority_tuning &hom_foot_l1_priority_tuning() const
    {
        const TypeOf_hom_foot_l1_priority_tuning *value = static_cast<const TypeOf_hom_foot_l1_priority_tuning *>(GetAttributePointer(0xFD71320DC465809Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_foot_l1_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_foot_l1_priority_tuning)));
    }

    // key 0x1A61F1CCF11DBC89
    const TypeOf_hom_foot_l3_priority_tuning &hom_foot_l3_priority_tuning() const
    {
        const TypeOf_hom_foot_l3_priority_tuning *value = static_cast<const TypeOf_hom_foot_l3_priority_tuning *>(GetAttributePointer(0x1A61F1CCF11DBC89ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_foot_l3_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_foot_l3_priority_tuning)));
    }

    // key 0xDD2661F85B3FF040
    const TypeOf_hom_foot_l4_priority_tuning &hom_foot_l4_priority_tuning() const
    {
        const TypeOf_hom_foot_l4_priority_tuning *value = static_cast<const TypeOf_hom_foot_l4_priority_tuning *>(GetAttributePointer(0xDD2661F85B3FF040ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_foot_l4_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_foot_l4_priority_tuning)));
    }

    // key 0xB4A6D4A2CC757376
    const TypeOf_hom_head_l1_priority_tuning &hom_head_l1_priority_tuning() const
    {
        const TypeOf_hom_head_l1_priority_tuning *value = static_cast<const TypeOf_hom_head_l1_priority_tuning *>(GetAttributePointer(0xB4A6D4A2CC757376ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_head_l1_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_head_l1_priority_tuning)));
    }

    // key 0x56AF65D1AE1D909B
    const TypeOf_hom_head_l3_priority_tuning &hom_head_l3_priority_tuning() const
    {
        const TypeOf_hom_head_l3_priority_tuning *value = static_cast<const TypeOf_hom_head_l3_priority_tuning *>(GetAttributePointer(0x56AF65D1AE1D909Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_head_l3_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_head_l3_priority_tuning)));
    }

    // key 0x912BC24A5B7F7046
    const TypeOf_hom_head_l4_priority_tuning &hom_head_l4_priority_tuning() const
    {
        const TypeOf_hom_head_l4_priority_tuning *value = static_cast<const TypeOf_hom_head_l4_priority_tuning *>(GetAttributePointer(0x912BC24A5B7F7046ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_head_l4_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_head_l4_priority_tuning)));
    }

    // key 0xC6847E75A0578858
    const TypeOf_hom_leg_l1_priority_tuning &hom_leg_l1_priority_tuning() const
    {
        const TypeOf_hom_leg_l1_priority_tuning *value = static_cast<const TypeOf_hom_leg_l1_priority_tuning *>(GetAttributePointer(0xC6847E75A0578858ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_leg_l1_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_leg_l1_priority_tuning)));
    }

    // key 0xBC3D3839E5183F2D
    const TypeOf_hom_leg_l3_priority_tuning &hom_leg_l3_priority_tuning() const
    {
        const TypeOf_hom_leg_l3_priority_tuning *value = static_cast<const TypeOf_hom_leg_l3_priority_tuning *>(GetAttributePointer(0xBC3D3839E5183F2Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_leg_l3_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_leg_l3_priority_tuning)));
    }

    // key 0x6D611AE4C85069CE
    const TypeOf_hom_leg_l4_priority_tuning &hom_leg_l4_priority_tuning() const
    {
        const TypeOf_hom_leg_l4_priority_tuning *value = static_cast<const TypeOf_hom_leg_l4_priority_tuning *>(GetAttributePointer(0x6D611AE4C85069CEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_leg_l4_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_leg_l4_priority_tuning)));
    }

    // key 0xECEFCD2130A6592E
    const TypeOf_hom_torso_l1_priority_tuning &hom_torso_l1_priority_tuning() const
    {
        const TypeOf_hom_torso_l1_priority_tuning *value = static_cast<const TypeOf_hom_torso_l1_priority_tuning *>(GetAttributePointer(0xECEFCD2130A6592Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_torso_l1_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_torso_l1_priority_tuning)));
    }

    // key 0x2DA4BE8FEA601644
    const TypeOf_hom_torso_l3_priority_tuning &hom_torso_l3_priority_tuning() const
    {
        const TypeOf_hom_torso_l3_priority_tuning *value = static_cast<const TypeOf_hom_torso_l3_priority_tuning *>(GetAttributePointer(0x2DA4BE8FEA601644ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_torso_l3_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_torso_l3_priority_tuning)));
    }

    // key 0x76D37B4D28BEAC96
    const TypeOf_hom_torso_l4_priority_tuning &hom_torso_l4_priority_tuning() const
    {
        const TypeOf_hom_torso_l4_priority_tuning *value = static_cast<const TypeOf_hom_torso_l4_priority_tuning *>(GetAttributePointer(0x76D37B4D28BEAC96ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_hom_torso_l4_priority_tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_hom_torso_l4_priority_tuning)));
    }

    // key 0x68756CFEB1FF3428
    const TypeOf_max_change_azim_rate_per_second &max_change_azim_rate_per_second() const
    {
        const TypeOf_max_change_azim_rate_per_second *value = static_cast<const TypeOf_max_change_azim_rate_per_second *>(GetAttributePointer(0x68756CFEB1FF3428ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_max_change_azim_rate_per_second *>(Attrib::DefaultDataArea(sizeof(TypeOf_max_change_azim_rate_per_second)));
    }

    // key 0x0395642CA6FC543A
    const TypeOf_max_change_per_second &max_change_per_second() const
    {
        const TypeOf_max_change_per_second *value = static_cast<const TypeOf_max_change_per_second *>(GetAttributePointer(0x0395642CA6FC543Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_max_change_per_second *>(Attrib::DefaultDataArea(sizeof(TypeOf_max_change_per_second)));
    }

    // key 0xAB85397C101B0752
    const TypeOf_max_change_per_second_vehicle &max_change_per_second_vehicle() const
    {
        const TypeOf_max_change_per_second_vehicle *value = static_cast<const TypeOf_max_change_per_second_vehicle *>(GetAttributePointer(0xAB85397C101B0752ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_max_change_per_second_vehicle *>(Attrib::DefaultDataArea(sizeof(TypeOf_max_change_per_second_vehicle)));
    }

    // key 0xC5DD8C16C17E40AF
    const TypeOf_max_delay &max_delay() const
    {
        const TypeOf_max_delay *value = static_cast<const TypeOf_max_delay *>(GetAttributePointer(0xC5DD8C16C17E40AFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_max_delay *>(Attrib::DefaultDataArea(sizeof(TypeOf_max_delay)));
    }

    // key 0x780F5C816E00BDFC
    const TypeOf_max_rate_change &max_rate_change() const
    {
        const TypeOf_max_rate_change *value = static_cast<const TypeOf_max_rate_change *>(GetAttributePointer(0x780F5C816E00BDFCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_max_rate_change *>(Attrib::DefaultDataArea(sizeof(TypeOf_max_rate_change)));
    }

    // key 0x204DCC9296DC9400
    const TypeOf_max_relative_velocity &max_relative_velocity() const
    {
        const TypeOf_max_relative_velocity *value = static_cast<const TypeOf_max_relative_velocity *>(GetAttributePointer(0x204DCC9296DC9400ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_max_relative_velocity *>(Attrib::DefaultDataArea(sizeof(TypeOf_max_relative_velocity)));
    }

    // key 0x11FAA9AADDC78EC0
    const TypeOf_max_relative_velocity_vehicle &max_relative_velocity_vehicle() const
    {
        const TypeOf_max_relative_velocity_vehicle *value = static_cast<const TypeOf_max_relative_velocity_vehicle *>(GetAttributePointer(0x11FAA9AADDC78EC0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_max_relative_velocity_vehicle *>(Attrib::DefaultDataArea(sizeof(TypeOf_max_relative_velocity_vehicle)));
    }

    // key 0x50826A724457E49D
    const TypeOf_music_max_delay &music_max_delay() const
    {
        const TypeOf_music_max_delay *value = static_cast<const TypeOf_music_max_delay *>(GetAttributePointer(0x50826A724457E49Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_music_max_delay *>(Attrib::DefaultDataArea(sizeof(TypeOf_music_max_delay)));
    }

    // key 0x4CA607558B1CF440, array (max 95)
    const TypeOf_sfx_map &sfx_map(unsigned int index) const
    {
        const TypeOf_sfx_map *value = static_cast<const TypeOf_sfx_map *>(GetAttributePointer(0x4CA607558B1CF440ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_sfx_map *>(Attrib::DefaultDataArea(sizeof(TypeOf_sfx_map)));
    }

    unsigned int Num_sfx_map() const
    {
        return Get(0x4CA607558B1CF440ull).GetLength();
    }

    // key 0xCFDEBEDF121C9071
    const TypeOf_update_delay_rate &update_delay_rate() const
    {
        const TypeOf_update_delay_rate *value = static_cast<const TypeOf_update_delay_rate *>(GetAttributePointer(0xCFDEBEDF121C9071ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_update_delay_rate *>(Attrib::DefaultDataArea(sizeof(TypeOf_update_delay_rate)));
    }

    // key 0xE4BC6FE030A553C4
    const TypeOf_volume_outofbound &volume_outofbound() const
    {
        const TypeOf_volume_outofbound *value = static_cast<const TypeOf_volume_outofbound *>(GetAttributePointer(0xE4BC6FE030A553C4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_outofbound *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_outofbound)));
    }

    // key 0x32F9111CBF746F34
    const TypeOf_volume_prelandwhoosh &volume_prelandwhoosh() const
    {
        const TypeOf_volume_prelandwhoosh *value = static_cast<const TypeOf_volume_prelandwhoosh *>(GetAttributePointer(0x32F9111CBF746F34ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_prelandwhoosh *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_prelandwhoosh)));
    }

    // key 0x1F11951C2AF58CC7
    const TypeOf_volume_wind &volume_wind() const
    {
        const TypeOf_volume_wind *value = static_cast<const TypeOf_volume_wind *>(GetAttributePointer(0x1F11951C2AF58CC7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume_wind *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume_wind)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_GENERAL_H
