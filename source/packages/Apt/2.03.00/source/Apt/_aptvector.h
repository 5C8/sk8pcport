// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Apt's vector type: EA::String::BasicString used as a growable array (StringAsVectorEncoding,
/// StringAsVectorPolicy, VectorFactory).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (instances for
/// AptFileSavedInputState and AptSharedPtr<AptFile>), the Skate 2 PDB (Apt 2.07.01 _aptvector.h:105
/// for ReAlloc) and the Apt 3.02.02 _AptVector.h. That version allocates built-in element types
/// through APT_MALLOC_ARRAY (EA::Meta::IsBuiltIn); both instances here are class types, which take
/// the new[] path written below.

#ifndef ___APTVECTOR_H__
#define ___APTVECTOR_H__

#include <stddef.h>
#include <string.h>
#include "ea/string/basic_string.h"
#include "ea/string/meta_if.h"

#if defined _MSC_VER && _MSC_VER <= 1400
    #pragma warning( push )
    #pragma warning( disable: 4291 )
#endif

// -----------------------------------------------------------------------
/// Encoding whose "characters" are elements of type T.
template < class T >
struct StringAsVectorEncoding
{
    typedef T CharT;
};

// -----------------------------------------------------------------------
/// BasicString policy for vectors: one-element small buffer, debug iterators, elements copied by
/// assignment.
struct StringAsVectorPolicy : public EA::String::DefaultPolicy
{
    enum
    {
        SMALL_STRING_SIZE                = 1,
        ALLOW_LARGE_STRING               = true,
        USE_CAPACITY                     = true,
        ALLOW_IMPLICIT_CONVERSION        = false,
        ALLOW_NULL_STRING                = false,

        #if defined(EA_RELEASE_DEBUGGABLE)
            BOUNDS_CHECKING                  = false,
            USE_DEBUG_ITERATORS              = false
        #else
            BOUNDS_CHECKING                  = true,
            USE_DEBUG_ITERATORS              = true
        #endif
    };

    // 0x839E4988
    static float GrowthFactor()
    {
        return 2.0f;
    }

    /**
      \brief Reallocates an element array: new T[newNum], the first min(oldNum, newNum) elements
      assigned over, the old array deleted.
      \param ptr     The old array (NULL: just allocate).
      \param oldNum  Elements in the old array.
      \param newNum  Elements to allocate (0: only free).
      \return        The new array (NULL when newNum is 0).

      The copy loop advances ptr, so the delete [] gets the address past the copied elements unless
      none were copied (the binary does exactly this; a latent bug of the library).
    */
    // 0x83A14E30: ReAlloc<AptFileSavedInputState>
    // 0x83A27720: ReAlloc<AptSharedPtr<AptFile> >
    template < class T >
    static T* ReAlloc( const T* ptr, int oldNum, int newNum )
    {
        T* ret = 0;

        if ( !ptr )
        {
            return new T[ newNum ];
        }

        if ( newNum )
        {
            ret = new T[ newNum ];

            int numElem = newNum < oldNum ? newNum : oldNum;
            T* dst = ret;
            while ( numElem-- )
                *dst++ = *ptr++;
        }

        delete [] ptr;

        return ret;
    }

    /// Assigns [srcBegin, srcEnd) to the elements from dstBegin on; returns the end of the destination.
    // 0x83A07860: Copy<AptFileSavedInputState *, AptFileSavedInputState *>
    // 0x83A07A50: Copy<const AptFileSavedInputState *, AptFileSavedInputState *>
    // 0x83A07D58: Copy<const AptFileSavedInputState *, BasicString<StringAsVectorEncoding<AptFileSavedInputState>, StringAsVectorPolicy>::DbgIterator>
    // 0x83A07F08: Copy<BasicString<StringAsVectorEncoding<AptFileSavedInputState>, StringAsVectorPolicy>::DbgIterator, AptFileSavedInputState *>
    // 0x83A27668: Copy<AptSharedPtr<AptFile> *, AptSharedPtr<AptFile> *>
    // 0x83A279F0: Copy<const AptSharedPtr<AptFile> *, AptSharedPtr<AptFile> *>
    // 0x83A27BD8: Copy<const AptSharedPtr<AptFile> *, BasicString<StringAsVectorEncoding<AptSharedPtr<AptFile> >, StringAsVectorPolicy>::DbgIterator>
    // 0x83A27CF8: Copy<BasicString<StringAsVectorEncoding<AptSharedPtr<AptFile> >, StringAsVectorPolicy>::DbgIterator, AptSharedPtr<AptFile> *>
    template < class ForwardIterator, class OutputIterator >
    static OutputIterator Copy( ForwardIterator srcBegin, ForwardIterator srcEnd, OutputIterator dstBegin )
    {
        while ( srcBegin != srcEnd )
        {
            *dstBegin++ = *srcBegin++;
        }
        return dstBegin;
    }

    static char* Copy( const char* srcBegin, const char* srcEnd, char* dstBegin )
    {
        memcpy( dstBegin, srcBegin, static_cast< int >( srcEnd - srcBegin ) );
        return dstBegin + (srcEnd - srcBegin);
    }
};

// -----------------------------------------------------------------------
/// VectorFactory<T>::type is the vector of T.
template < class T >
struct VectorFactory
{
    typedef EA::String::BasicString< StringAsVectorEncoding< T >, StringAsVectorPolicy > type;
};

#if defined _MSC_VER && _MSC_VER <= 1400
    #pragma warning( pop )
#endif

#endif  //  ___APTVECTOR_H__
