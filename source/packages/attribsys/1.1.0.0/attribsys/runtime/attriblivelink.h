// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Live link: edits of the attribute database sent from the editing tool while the game runs
/// (decoded and applied by DecodeLiveLinkMessage, undone by the Revert functions), and the
/// tweak messages the game sends back.
/// AttribSys.lib shipped without debug info: this header was rebuilt from the binary (the PDB file
/// lists name it; declarations as in AttribSys 1.0.8.5's attriblivelink.h, with this version's
/// signatures from the mangled names).

#ifndef ATTRIBSYS_RUNTIME_ATTRIBLIVELINK_H
#define ATTRIBSYS_RUNTIME_ATTRIBLIVELINK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {

// EDecodeResult was in generated/attribsys/codegen.h (generator).

/// Results of decoding a live link message (an edit of the database).
enum EDecodeResult
{
    kDecodeSuccessful = 0,
    kDecodeMalformedObjectName = 1,
    kDecodeMalformedFixupList = 2,
    kDecodeUnableToAllocateEditRecord = 3,
    kDecodeCannotFindObject = 4,
    kDecodeObjectAlreadyExists = 5,
    kDecodeFailedOnInternalInconsistency = 6,
    kDecodeInvalidOperation = 7,
    kDecodeFailedToRemoveCollection = 8,
    kDecodeFailedToRemoveAttribute = 9,
    kDecodeFailedToAddCollection = 10,
    kDecodeFailedToAddAttribute = 11,
    kDecodeFailedToSetAttributeLength = 12,
};

/// Sets the function told about each applied edit (collection, attribute key).
void SetEditNotifier(void (*func)(const Collection *, unsigned __int64));

/// Sets the function the tweak messages go out through.
void SetMessageSender(void (*func)(const char *msg));

/// Decodes a live link message and applies the edit it carries.
EDecodeResult DecodeLiveLinkMessage(const char *data);

/// Undoes every edit.
void RevertAllEdits();

/// Undoes the edits of a class.
void RevertClassEdits(unsigned __int64 classKey);

/// Undoes the edits of a collection.
void RevertCollectionEdits(unsigned __int64 classKey, unsigned __int64 collectionKey);

/// Undoes the edits of an attribute.
void RevertAttributeEdits(unsigned __int64 classKey, unsigned __int64 collectionKey, unsigned __int64 attribKey);

/// Undoes the edits of one element of an attribute.
void RevertEdit(unsigned __int64 classKey, unsigned __int64 collectionKey, unsigned __int64 attribKey,
                unsigned int index);

/// Writes bytes bytes of value as lower case hexadecimal text (two digits a byte, terminated).
void ValueToText(const void *value, unsigned int bytes, char *text);

/// Sends the tool a tweak of field fieldName of element index of an attribute, as text.
void TweakAttribute(Attribute &a, unsigned int index, const char *fieldName, const char *value);

/// Sends the tool a tweak of field fieldName of element index of an attribute, as bytes.
void TweakAttribute(Attribute &a, unsigned int index, const char *fieldName, const void *data, unsigned int bytes);

/// Sends the tool a tweak of field fieldName of element index of an attribute.
// not in the binary (inline)
template <typename TYPE>
void TweakAttribute(Attribute &a, unsigned int index, const char *fieldName, const TYPE &value)
{
    TweakAttribute(a, index, fieldName, &value, sizeof(TYPE));
}

} // namespace Attrib

#endif // ATTRIBSYS_RUNTIME_ATTRIBLIVELINK_H
