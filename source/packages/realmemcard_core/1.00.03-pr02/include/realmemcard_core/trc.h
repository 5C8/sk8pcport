// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::Trc: a TRC message with its answer options.

#ifndef REALMEMCARD_CORE_TRC_H
#define REALMEMCARD_CORE_TRC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "message.h"
#include "EASTL/string.h"

namespace RealmcCore {

/// A TRC (certification requirement) message for the game to show: message id and text, and up to four
/// options (id and text each) the user can answer with.
struct Trc
{
    /// One answer option of a Trc message.
    struct Option
    {
        unsigned int msgId;
        eastl::basic_string<wchar_t,allocator> msg;

        Option(const Option &);

        Option();

    private:
        Option &operator=(const Option &);
    };

    unsigned int msgId;
    eastl::basic_string<wchar_t,allocator> msg;
    unsigned int numOptions;
    Trc::Option options[4];

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

private:
    Trc();

public:
    Trc(int, int, const eastl::basic_string<wchar_t,allocator> &, const eastl::basic_string<wchar_t,allocator> &);

    Trc(int, int, const eastl::basic_string<wchar_t,allocator> &, int);

    Trc(int, int, int);

    Trc(int, int, const eastl::basic_string<wchar_t,allocator> &);

    Trc(int, int);

    Trc(const Trc &);

    /**
      \brief Packs four option message ids (one byte each, option1 lowest) into one int for the constructors.
    */
    // 0x83A5AFB0
    static int PackMsgOptions(int option1, int option2, int option3, int option4)
    {
        return (((((option4 << 8) | option3) << 8) | option2) << 8) | option1;
    }

private:
    Trc &operator=(const Trc &);

    void _SetMsgOptions(int);
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_TRC_H
