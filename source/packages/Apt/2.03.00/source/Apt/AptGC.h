// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptGC: Apt's garbage collector of AptValueGC objects (code in AptGC.cpp).
/// Apt.lib shipped without debug info: declared from the binary's four AptGC symbols, in the form
/// of the Apt 3.02.02 AptGC.h (file name from that version; UNPROVEN for this one).

#ifndef APT_APTGC_H
#define APT_APTGC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"

/// The garbage collector: static functions only (never instantiated).
class AptGC
{
public:
    static void Initialize();

    static void CleanUnreachable();

    static void CleanAll();

private:
    static void sReferenceRegistrationCb(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag);
};

/// Makes every reference to \a pValue refer to \a pNewObj (a free function in this version; Apt
/// 3.02.02 made it AptGC::ReplaceReferences, with the same defaults).
void ReplaceReferences(AptValue *pValue, AptValue *pNewObj, AptValue **pAllocatedValues = NULL, int nItemsInArray = 0);

class AptCIH;

/// Prints the external references that keep a zombie animation alive, as XML (a free function in
/// this version; Apt 3.02.02 AptGC::PrintZombieExternalReferenceMapXML).
void PrintZombieExternalReferenceMapXML(AptCIH *pParent);

#endif // APT_APTGC_H
