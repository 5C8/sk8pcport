// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRegister: the shared register values (one per register, AptInitParmsT::iRegArraySize).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary and Apt 3.02.02
/// AptValue/AptRegister.cpp (without its memory metrics overflow handling). The binary's assert
/// names this file "AptValue\AptRegister.cpp" (a relative path; #line gives it with the binary's line).

#include "_Apt.h"
#include "AptValue/AptRegister.h"

AptRegister *AptRegister::s_RegisterArray = NULL;
int AptRegister::s_nMaxRegisters = 0;

/**
  \brief Allocates the register values and numbers them.
*/
// 0x83A0A2B0
void AptRegister::Initialize()
{
    s_nMaxRegisters = gAptInitParms.iRegArraySize;
    if (s_RegisterArray == NULL)
    {
        s_RegisterArray = new AptRegister[s_nMaxRegisters];
        for (int i = 0; i < s_nMaxRegisters; i++)
        {
            s_RegisterArray[i].nVal = i;
        }
    }
}

/**
  \brief Deletes the register values (marked destroyed first).
*/
// 0x839F4648
void AptRegister::Shutdown()
{
    if (s_RegisterArray != NULL)
    {
        for (int i = 0; i < s_nMaxRegisters; i++)
        {
            s_RegisterArray[i].SetDestroyedGC();
        }
        delete[] s_RegisterArray;
        s_RegisterArray = NULL;
    }
}

/**
  \brief The register value of an index.
  \param nVal  The index.
  \return      The shared value, or NULL (asserting) past the array.
*/
// 0x839E8710
AptRegister *AptRegister::Create(int nVal)
{
    if (s_RegisterArray != NULL)
    {
#line 154 "AptValue\\AptRegister.cpp"
        APT_ASSERT(nVal < s_nMaxRegisters && "Apt - Please increase the iRegArraySize member in AptInitParmsT while calling initializing Apt");
        if (nVal < s_nMaxRegisters)
        {
            return (&s_RegisterArray[nVal]);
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
