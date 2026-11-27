// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Meta::If and EA::Meta::IsSame: compile-time type selection for EA::String::BasicString.
/// Apt.lib shipped without debug info: this header was rebuilt from the Apt 3.02.02 meta_if.h (the
/// Skate 2 PDB names ea/string/meta_if.h in Apt 2.07.01). Types only; nothing of it is in the binary.

#ifndef EA_META_IF_H
#define EA_META_IF_H

namespace EA
{
    namespace Meta
    {
        /// Selects A when Condition is true, else B (VC 7.0 and older need the nested-template form).
        #if defined  _MSC_VER && _MSC_VER <= 1300
            namespace WorkAround
            {
                template < bool Condition >
                struct IfImpl
                {
                    template < class A, class B >
                    struct Clauses
                    {
                        typedef A type;
                    };
                };

                template <>
                struct IfImpl< false >
                {
                    template < class A, class B >
                    struct Clauses
                    {
                        typedef B type;
                    };
                };
            } // Namespace WorkAround

            template < bool Condition, class A, class B >
            struct If
            {
                typedef typename WorkAround::IfImpl< Condition >::template Clauses< A, B >::type type;
            };
        #else
            template < bool Condition, class A, class B >
            struct If
            {
                typedef A type;
            };

            template < class A, class B >
            struct If< false, A, B >
            {
                typedef B type;
            };
        #endif

        namespace Impl
        {
            /// Result types of IsSameTester, told apart by their sizes.
            class TrueType { char m; };
            class FalseType { TrueType m[ 2 ]; };

            template < class T >
                TrueType IsSameTester( T*, T* );

            FalseType IsSameTester( ... );
        }

        /// value is true when A and B are the same type.
        template < class A, class B >
        struct IsSame
        {
            enum
            {
                value = sizeof( Impl::IsSameTester( (A*)0, (B*)0 ) ) == sizeof( Impl::TrueType )
            };
        };
    }
}

#endif
