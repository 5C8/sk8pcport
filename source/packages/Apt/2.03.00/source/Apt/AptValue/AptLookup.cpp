// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptLookup: the shared constant pool lookup values (one per index, AptInitParmsT::iLookupArraySize).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary and Apt 3.02.02
/// AptValue/AptLookup.cpp (without its memory metrics overflow handling). The binary's assert
/// names this file "AptValue\AptLookup.cpp" (a relative path; #line gives it with the binary's line).

#include "_Apt.h"
#include "AptValue/AptLookup.h"

AptLookup *AptLookup::s_LookupArray = NULL;
int AptLookup::s_nMaxLookups = 0;

/**
  \brief Allocates the lookup values and numbers them.
*/
// 0x83A0A070
void AptLookup::Initialize()
{
    s_nMaxLookups = gAptInitParms.iLookupArraySize;
    if (s_LookupArray == NULL)
    {
        s_LookupArray = new AptLookup[s_nMaxLookups];
        for (int i = 0; i < s_nMaxLookups; i++)
        {
            s_LookupArray[i].nLookup = i;
        }
    }
}

/**
  \brief Deletes the lookup values (marked destroyed first).
*/
// 0x839F4590
void AptLookup::Shutdown()
{
    if (s_LookupArray != NULL)
    {
        for (int i = 0; i < s_nMaxLookups; i++)
        {
            s_LookupArray[i].SetDestroyedGC();
        }
        delete[] s_LookupArray;
        s_LookupArray = NULL;
    }
}

/**
  \brief The lookup value of an index.
  \param nVal  The index.
  \return      The shared value, or NULL (asserting) past the array.
*/
// 0x839E8688
AptLookup *AptLookup::Create(int nVal)
{
    if (s_LookupArray != NULL)
    {
#line 154 "AptValue\\AptLookup.cpp"
        APT_ASSERT(nVal < s_nMaxLookups && "Apt- Please increase the iLookupArraySize member in AptInitParmsT while calling initializing Apt");
        if (nVal < s_nMaxLookups)
        {
            return (&s_LookupArray[nVal]);
        }
        else
        {
            return NULL;
        }
    }
    else
    {
        return NULL;
    }
}
