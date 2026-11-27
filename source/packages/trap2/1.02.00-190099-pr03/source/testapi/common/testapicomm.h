// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Trap::TestAPIComm: the connection of the trap2 test API to the TRAP server (framed sends over an
/// rw::Socket; the implementation class is in commlayer/trapcomm/TestAPIComm.cpp).
///
/// The trap2 library shipped without debug info, so this header was rebuilt from the binary (class from
/// the Skate 2 PDB, which the Skate 1 code matches).

#ifndef TESTAPI_COMMON_TESTAPICOMM_H
#define TESTAPI_COMMON_TESTAPICOMM_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Trap {

/// Connects to the TRAP server (or, for the address "0.0.0.0", waits for it to connect) and sends
/// it framed messages.
class TestAPIComm
{
public:
    class PrivateClass;

private:
    Trap::TestAPIComm::PrivateClass *mPrivate;

public:
    TestAPIComm(const char *, const int);

    ~TestAPIComm();

    void SendMsg(void *, const unsigned int);

    // Declared as Skate 2 has it; Skate 1's TestAPIComm.cpp defines a free Trap::GetMessage() instead.
    void *GetMessage();

    static void *operator new(unsigned int);

    static void operator delete(void *);
};

} // namespace Trap

#endif // TESTAPI_COMMON_TESTAPICOMM_H
