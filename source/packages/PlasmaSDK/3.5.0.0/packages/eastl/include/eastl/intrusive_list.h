// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Intrusive list header of PlasmaSDK (3.5.0.0\packages\eastl\include\eastl).
///
/// Recreated (files1): the PDB names it in the file lists of 1 module
/// (BB_runtime.PlasmaSDK_main.cpp.aNsoF0oIXrQH91dHT9TdDg.obj), but no function or line record of the binary
/// comes from it, so no code from it survives. It declares intrusive_list_node and intrusive_list_base, the
/// type-independent part of intrusive_list (reverse and validate are in intrusive_list.cpp): the binary has
/// no intrusive_list instantiation, so only what those two functions need is known (the declarations are
/// those of the game's EASTL 1.05 intrusive_list.h, as the PDB lists them).
/// A newer version is in the references: Extra AE Stuff\Extra Code\EASTL\intrusive_list.h.

#ifndef PLASMASDK_EASTL_INTRUSIVE_LIST_H
#define PLASMASDK_EASTL_INTRUSIVE_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

namespace plasma_eastl {

/// intrusive_list_node
///
/// The links an intrusive_list element derives from. By design this is a POD, as user structs
/// inherit from it and may wish to remain POD themselves.
///
struct intrusive_list_node
{
    intrusive_list_node *mpNext;
    intrusive_list_node *mpPrev;
};

/// intrusive_list_base
///
/// The type-independent part of intrusive_list: the anchor node, from and to which the elements
/// are linked in a ring.
///
class intrusive_list_base
{
public:
    typedef unsigned int size_type;
    typedef int difference_type;

protected:
    intrusive_list_node mAnchor;    ///< Sentinel node (end). All data nodes are linked in a ring from this node.

public:
    intrusive_list_base();

    bool empty() const;

    unsigned int size() const;

    void clear();

    void pop_front();

    void pop_back();

    void reverse();

    bool validate() const;
};

} // namespace plasma_eastl

#endif // PLASMASDK_EASTL_INTRUSIVE_LIST_H
