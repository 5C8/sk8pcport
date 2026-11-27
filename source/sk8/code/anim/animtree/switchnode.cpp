// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SwitchNode: case selection from settable attributes, and the debug dump.

#include "switchnode.h"

#include "settableatt.h"
#include "anim/animdebugdumper.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "EASTL/fixed_map.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/assert.h"

namespace Anim {
namespace AnimTree {

/**
  \brief Selects the case named by the attributes (until one has been selected) and passes the
         attributes on to every child.
  \param atts  The attributes set from game code.
  \return      true if a child took the attributes.
*/
// 0x82852F88 (#line: the assert reports line 19, as in the binary)
bool SwitchNode::SetAttributes(const SettableAtts &atts)
{
#line 19
    XCORE_ASSERT_MSG(mNbChildren > 0, "SwitchNode -- No Children Selected");

    if (!mHasBeenSet)
    {
        for (SettableAtts::const_iterator att = atts.begin(); att != atts.end(); ++att)
        {
            // The case names and the children are parallel arrays.
            Children::iterator child = mChildren.begin();
            for (AttrNames::iterator name = mAttrNames.begin(); name != mAttrNames.end(); ++child, ++name)
            {
                if (*name == att->mAttr.GetName())
                {
                    mSelected = *child;
                    mHasBeenSet = true;
                    break;
                }
            }
        }
    }

    bool taken = false;
    for (Children::iterator child = mChildren.begin(); child != mChildren.end(); ++child)
        taken = taken || (*child)->SetAttributes(atts);

    return taken;
}

/**
  \brief Dumps the selected child.
  \param indentLevel  Indentation of the dump.
  \param dumper       The dumper.
*/
// 0x8283F660
void SwitchNode::DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
{
    mSelected->DebugDump(indentLevel, dumper);
}

} // namespace AnimTree
} // namespace Anim
