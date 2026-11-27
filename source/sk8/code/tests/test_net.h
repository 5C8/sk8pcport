// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Sk8::Net::Ptr test: reference counts of a counted object held by an AutoPtr and a Ptr.

#ifndef TESTS_TEST_NET_H
#define TESTS_TEST_NET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "NetPtr.h"
#include "support.h"

/// The network pointer test.
class TestNet
{
public:
    /// A reference-counted object of the test that counts its live instances (Count).
    class MyPtrClass : public Sk8::Net::PtrBase
    {
    public:
        // 0x8308E6E0
#line 8
        MyPtrClass()
        {
            ++Count();
        }

        // 0x8308E740
#line 14
        virtual ~MyPtrClass()
        {
            --Count();
        }

        /// The number of live MyPtrClass objects.
        // 0x8308AF10
#line 21
        static int &Count()
        {
            static int sCount;
            return sCount;
        }

        /// A new object, for AutoPtr.
        // 0x8308E768
#line 27
        static TestNet::MyPtrClass *Create()
        {
            return new MyPtrClass();
        }
    };

    typedef Sk8::Net::Ptr<TestNet::MyPtrClass> MyPtr;
    typedef Sk8::Net::AutoPtr<TestNet::MyPtrClass> MyAutoPtr;

    /// An AutoPtr creates the object; a second Ptr adds a reference; the last one deletes it.
    // 0x8308EF30
#line 37
    void TestNetPtr()
    {
        TESTS_ASSERT(MyPtrClass::Count() == 0);
        {
            MyAutoPtr ptr;
            TESTS_ASSERT(MyPtrClass::Count() == 1);
            TESTS_ASSERT(ptr->UseCount() == 1);
            {
                // A second reference to the same object.
                MyPtr ptr2(ptr);
                TESTS_ASSERT(ptr->UseCount() == 2);
            }
            TESTS_ASSERT(ptr->UseCount() == 1);
        }
        TESTS_ASSERT(MyPtrClass::Count() == 0);
    }
};

#endif // TESTS_TEST_NET_H
