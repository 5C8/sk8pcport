// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MenuUtil: helpers that build debug menu enum items listing files, attribute collections or
/// locations.

#ifndef UTIL_MENU_MENUUTIL_H
#define UTIL_MENU_MENUUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "EASTL/vector.h"

struct tCFMEnumTag;
class cAlphabetEnumMenuItem;
class cEnumMenuItem;
namespace rw {
namespace core {
namespace filesys {

class DirectoryEntry;

} // namespace filesys
} // namespace core
} // namespace rw

namespace Sk8 {
namespace MenuUtil {

/// CreateCollectionEnumMenuItem's data: the attribute collections of class ClassKey (only the leaf
/// collections when LeafCollectionsOnly, only those under DescendantKey when it is set), passed through
/// FilterCallback and SortCallback, become the tags of a cAlphabetEnumMenuItem (EnumMenuItem, menu
/// id MenuID) whose value is EnumValue.
struct tCollectionEnumMenuData
{
    typedef void (*tCollectionFilterCallback)(eastl::vector<unsigned __int64,eastl::allocator> &);
    typedef void (*tCollectionSortCallback)(eastl::vector<unsigned __int64,eastl::allocator> &);
    bool LeafCollectionsOnly;
    unsigned __int64 ClassKey;
    unsigned __int64 NameKey;
    unsigned __int64 DescendantKey;
    eastl::basic_string<char,eastl::allocator> NameString;
    void (*FilterCallback)(eastl::vector<unsigned __int64,eastl::allocator> &);
    void (*SortCallback)(eastl::vector<unsigned __int64,eastl::allocator> &);
    int MenuID;
    eastl::vector<unsigned __int64,eastl::allocator> CollectionKeyVector;
    int NumEnums;
    int EnumValue;
    tCFMEnumTag *EnumTags;
    cAlphabetEnumMenuItem *EnumMenuItem;

    // 0x829F60F8
    tCollectionEnumMenuData()
    : LeafCollectionsOnly(true),
      ClassKey(0),
      NameKey(0),
      DescendantKey(0),
      FilterCallback(NULL),
      SortCallback(NULL),
      MenuID(-1),
      NumEnums(0),
      EnumValue(0),
      EnumTags(NULL),
      EnumMenuItem(NULL)
    {
    }
};

/// CreateFileEnumMenuItem's data: the files in directory_path that match wild_card (and that
/// validCallback accepts, when set) become the tags of a cEnumMenuItem (enum_menu_item, menu id menu_id).
struct tCreateFileEnumMenuData
{
    typedef bool (*tValidFileCallback)(const tCreateFileEnumMenuData &, rw::core::filesys::DirectoryEntry &);
    const char *directory_path;
    const char *wild_card;
    int menu_id;
    bool (*validCallback)(const tCreateFileEnumMenuData &, rw::core::filesys::DirectoryEntry &);
    int num_files;
    int enum_value;
    tCFMEnumTag *enum_tags;
    cEnumMenuItem *enum_menu_item;

    // 0x82BEA160
    tCreateFileEnumMenuData()
    : validCallback(NULL)
    {
    }
};

/// CreateLocationEnumMenuItem's data: the locations of the XML file FileName ("Location" entries of its
/// "LocationTable", read by cEnumTagParser into TagVector) become the tags of a cAlphabetEnumMenuItem
/// (EnumMenuItem, menu id MenuID).
struct tCreateLocationEnumMenuData
{
    /// One location read from the file: its name.
    struct tLocationTagData
    {
        eastl::basic_string<char,eastl::allocator> Name;
    };

    enum
    {
        kInvalidLocation = -1,
    };

    eastl::basic_string<char,eastl::allocator> FileName;
    int MenuID;
    eastl::vector<tCreateLocationEnumMenuData::tLocationTagData *,eastl::allocator> TagVector;
    int NumEnums;
    int EnumValue;
    tCFMEnumTag *EnumTags;
    cAlphabetEnumMenuItem *EnumMenuItem;

    // 0x82BF86E8
    tCreateLocationEnumMenuData()
    : MenuID(-1),
      NumEnums(0),
      EnumValue(0),
      EnumTags(NULL),
      EnumMenuItem(NULL)
    {
    }
};

void FillFileEnumDataStruct(tCreateFileEnumMenuData &data, int endTruncation);

bool CreateFileEnumMenuItem(const char *caption, tCreateFileEnumMenuData &data, int endTruncation);

void DestroyFileEnumMenuItem(tCreateFileEnumMenuData &data);

void RebuildFileEnumMenuItem(tCreateFileEnumMenuData &data, int endTruncation);

bool CreateCollectionEnumMenuItem(const char *caption, tCollectionEnumMenuData &data);

void DestroyCollectionEnumMenuItem(tCollectionEnumMenuData &data);

bool CreateLocationEnumMenuItem(const char *caption, tCreateLocationEnumMenuData &data);

void DestroyLocationEnumMenuItem(tCreateLocationEnumMenuData &data);

void RebuildLocationEnumMenuItem(tCreateLocationEnumMenuData &data);

void FillLocationEnumDataStruct(tCreateLocationEnumMenuData &data);

} // namespace MenuUtil
} // namespace Sk8

#endif // UTIL_MENU_MENUUTIL_H
