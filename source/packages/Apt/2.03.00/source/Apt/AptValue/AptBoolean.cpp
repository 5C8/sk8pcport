// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptBoolean: the two shared ActionScript booleans (true and false), created at initialization
/// and deleted at shutdown.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary and Apt 3.02.02
/// AptValue/AptBoolean.cpp (whose operators new/delete are still in the header in this version).

#include "_Apt.h"
#include "AptValue/aptboolean.h"

#include "AptValue/AptBoolean.inl"

AptBoolean *AptBoolean::spBooleanFalse = NULL;
AptBoolean *AptBoolean::spBooleanTrue = NULL;

/**
  \brief Creates the two booleans (once).
*/
// 0x83A03348
void AptBoolean::Initialize()
{
    if (spBooleanFalse == NULL || spBooleanTrue == NULL)
    {
        spBooleanFalse = new AptBoolean(false);
        spBooleanTrue = new AptBoolean(true);
    }
}

/**
  \brief Deletes the two booleans.
*/
// 0x839E6920
void AptBoolean::Shutdown()
{
    if (spBooleanFalse != NULL)
    {
        spBooleanFalse->ForceDelete();
        spBooleanFalse = NULL;
    }
    if (spBooleanTrue != NULL)
    {
        spBooleanTrue->ForceDelete();
        spBooleanTrue = NULL;
    }
}
