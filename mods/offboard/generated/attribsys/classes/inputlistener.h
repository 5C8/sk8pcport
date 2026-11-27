// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::inputlistener: generated accessors for the "inputlistener" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x5149AE9F16190257 = Attrib::StringHash64("inputlistener"); layout 0 bytes, 13 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_INPUTLISTENER_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_INPUTLISTENER_H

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

class inputlistener : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_Key_DB0B25522A3AA884;
    typedef Sk8::PointNegGraphData16 TypeOf_OBL_MagVsAngleStick;
    typedef Sk8::PointNegGraphData16 TypeOf_OBL_TurnVSAngleLStick;
    typedef Sk8::PointNegGraphData16 TypeOf_OBL_TurnVSAngleRStick;
    typedef Sk8::PointNegGraphData8 TypeOf_OB_MagVsAngleStick;
    typedef Sk8::PointNegGraphData8 TypeOf_OB_TurnVsAngleLStick;
    typedef Sk8::PointNegGraphData8 TypeOf_OB_TurnVsAngleRStick;
    typedef Sk8::PointNegGraphData8 TypeOf_RST_PushScalarVsAngle;
    typedef Sk8::PointNegGraphData16 TypeOf_RST_RotationVsAngle;
    typedef Sk8::PointNegGraphData8 TypeOf_RST_StrafeVsAngle;
    typedef float TypeOf_StickMagnitudeHeldMinTime;
    typedef float TypeOf_StickMagnitudeMinToCountHeld;
    typedef Sk8::PointNegGraphData8 TypeOf_TurnVsSpeed;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x5149AE9F16190257ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::inputlistener");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::inputlistener");
    }

    inputlistener(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    inputlistener(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~inputlistener()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xDB0B25522A3AA884
    const TypeOf_Key_DB0B25522A3AA884 &Key_DB0B25522A3AA884() const
    {
        const TypeOf_Key_DB0B25522A3AA884 *value = static_cast<const TypeOf_Key_DB0B25522A3AA884 *>(GetAttributePointer(0xDB0B25522A3AA884ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_DB0B25522A3AA884 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_DB0B25522A3AA884)));
    }

    // key 0x9B941C683F390916
    const TypeOf_OBL_MagVsAngleStick &OBL_MagVsAngleStick() const
    {
        const TypeOf_OBL_MagVsAngleStick *value = static_cast<const TypeOf_OBL_MagVsAngleStick *>(GetAttributePointer(0x9B941C683F390916ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OBL_MagVsAngleStick *>(Attrib::DefaultDataArea(sizeof(TypeOf_OBL_MagVsAngleStick)));
    }

    // key 0xCAC40CCB7D0E2C8C
    const TypeOf_OBL_TurnVSAngleLStick &OBL_TurnVSAngleLStick() const
    {
        const TypeOf_OBL_TurnVSAngleLStick *value = static_cast<const TypeOf_OBL_TurnVSAngleLStick *>(GetAttributePointer(0xCAC40CCB7D0E2C8Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OBL_TurnVSAngleLStick *>(Attrib::DefaultDataArea(sizeof(TypeOf_OBL_TurnVSAngleLStick)));
    }

    // key 0x8BAB9BEF5C8DAA02
    const TypeOf_OBL_TurnVSAngleRStick &OBL_TurnVSAngleRStick() const
    {
        const TypeOf_OBL_TurnVSAngleRStick *value = static_cast<const TypeOf_OBL_TurnVSAngleRStick *>(GetAttributePointer(0x8BAB9BEF5C8DAA02ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OBL_TurnVSAngleRStick *>(Attrib::DefaultDataArea(sizeof(TypeOf_OBL_TurnVSAngleRStick)));
    }

    // key 0x2D55EB3B4B38E247
    const TypeOf_OB_MagVsAngleStick &OB_MagVsAngleStick() const
    {
        const TypeOf_OB_MagVsAngleStick *value = static_cast<const TypeOf_OB_MagVsAngleStick *>(GetAttributePointer(0x2D55EB3B4B38E247ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OB_MagVsAngleStick *>(Attrib::DefaultDataArea(sizeof(TypeOf_OB_MagVsAngleStick)));
    }

    // key 0xCD28E026C7A45F98
    const TypeOf_OB_TurnVsAngleLStick &OB_TurnVsAngleLStick() const
    {
        const TypeOf_OB_TurnVsAngleLStick *value = static_cast<const TypeOf_OB_TurnVsAngleLStick *>(GetAttributePointer(0xCD28E026C7A45F98ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OB_TurnVsAngleLStick *>(Attrib::DefaultDataArea(sizeof(TypeOf_OB_TurnVsAngleLStick)));
    }

    // key 0xEBCA2E67F2C3AC51
    const TypeOf_OB_TurnVsAngleRStick &OB_TurnVsAngleRStick() const
    {
        const TypeOf_OB_TurnVsAngleRStick *value = static_cast<const TypeOf_OB_TurnVsAngleRStick *>(GetAttributePointer(0xEBCA2E67F2C3AC51ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OB_TurnVsAngleRStick *>(Attrib::DefaultDataArea(sizeof(TypeOf_OB_TurnVsAngleRStick)));
    }

    // key 0x05BA8B52C23B3481
    const TypeOf_RST_PushScalarVsAngle &RST_PushScalarVsAngle() const
    {
        const TypeOf_RST_PushScalarVsAngle *value = static_cast<const TypeOf_RST_PushScalarVsAngle *>(GetAttributePointer(0x05BA8B52C23B3481ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RST_PushScalarVsAngle *>(Attrib::DefaultDataArea(sizeof(TypeOf_RST_PushScalarVsAngle)));
    }

    // key 0x9ADFC2E222938C1E
    const TypeOf_RST_RotationVsAngle &RST_RotationVsAngle() const
    {
        const TypeOf_RST_RotationVsAngle *value = static_cast<const TypeOf_RST_RotationVsAngle *>(GetAttributePointer(0x9ADFC2E222938C1Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RST_RotationVsAngle *>(Attrib::DefaultDataArea(sizeof(TypeOf_RST_RotationVsAngle)));
    }

    // key 0x1A1A7AC37A72DF87
    const TypeOf_RST_StrafeVsAngle &RST_StrafeVsAngle() const
    {
        const TypeOf_RST_StrafeVsAngle *value = static_cast<const TypeOf_RST_StrafeVsAngle *>(GetAttributePointer(0x1A1A7AC37A72DF87ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RST_StrafeVsAngle *>(Attrib::DefaultDataArea(sizeof(TypeOf_RST_StrafeVsAngle)));
    }

    // key 0x3099C9CC4360A049
    const TypeOf_StickMagnitudeHeldMinTime &StickMagnitudeHeldMinTime() const
    {
        const TypeOf_StickMagnitudeHeldMinTime *value = static_cast<const TypeOf_StickMagnitudeHeldMinTime *>(GetAttributePointer(0x3099C9CC4360A049ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_StickMagnitudeHeldMinTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_StickMagnitudeHeldMinTime)));
    }

    // key 0x1F3C1C1C68AF4C23
    const TypeOf_StickMagnitudeMinToCountHeld &StickMagnitudeMinToCountHeld() const
    {
        const TypeOf_StickMagnitudeMinToCountHeld *value = static_cast<const TypeOf_StickMagnitudeMinToCountHeld *>(GetAttributePointer(0x1F3C1C1C68AF4C23ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_StickMagnitudeMinToCountHeld *>(Attrib::DefaultDataArea(sizeof(TypeOf_StickMagnitudeMinToCountHeld)));
    }

    // key 0x2F41728BA4D5E506
    const TypeOf_TurnVsSpeed &TurnVsSpeed() const
    {
        const TypeOf_TurnVsSpeed *value = static_cast<const TypeOf_TurnVsSpeed *>(GetAttributePointer(0x2F41728BA4D5E506ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TurnVsSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_TurnVsSpeed)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_INPUTLISTENER_H
