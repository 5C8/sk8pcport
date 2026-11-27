// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionListContainer and the connection's lists: account countries, suggested names, sub-accounts.

#ifndef FESL_INTERNAL_CONNECTION_CONNECTIONLISTS_H
#define FESL_INTERNAL_CONNECTION_CONNECTIONLISTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/string.h"
#include "eastl/vector.h"
#include "fesl/connection.h"
#include "fesl/debug.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/heapstore.h"

#include <string.h>

namespace Fesl {

/// A list of copied items: Add and InsertItemAtIndex copy the item into memory from the Fesl internal
/// allocator and keep the pointer; the vector of pointers is allocated there too (Allocate, or the first
/// Add). Base of the connection's list implementations below. The member functions sit on the lines of the
/// original header, which the FESL_VERIFY lines (__LINE__) depend on.
template <typename T>
class ConnectionListContainer
{
    typedef plasma_eastl::vector<T *,plasma_eastl::allocator> ItemList;
    typedef T **ItemListItr;
    plasma_eastl::vector<T *,plasma_eastl::allocator> *mList;

public:
    // 0x832AAB10: ConnectionListContainer<AccountCountryListItem>
    // 0x832AB1B0: ConnectionListContainer<plasma_eastl::basic_string<char> >
    ConnectionListContainer() : mList(NULL) {}

    // 0x832AAB48: ConnectionListContainer<AccountCountryListItem>
    // 0x832AB1E8: ConnectionListContainer<plasma_eastl::basic_string<char> >
    ~ConnectionListContainer() { Free(); }

    // 0x832AAB70: ConnectionListContainer<AccountCountryListItem>
    // 0x832AB210: ConnectionListContainer<plasma_eastl::basic_string<char> >
    void Allocate(int size)
    {
        Free();

        if (mList == NULL)
        {
            // The vector object itself lives in Fesl memory: allocate it, then construct it in place.
            mList = (ItemList *)AllocatorImpl::InternalInstance()->Alloc(sizeof(ItemList), ALLOCATION_TYPE_DEFAULT);
            new (mList) ItemList;
        }

        if (size > 0)
            mList->reserve(size);
    }

    // 0x832AAC60: ConnectionListContainer<AccountCountryListItem>
    // 0x832AB300: ConnectionListContainer<plasma_eastl::basic_string<char> >
    void Free()
    {
        if (mList != NULL)
        {
            for (ItemListItr it = mList->begin(), itEnd = mList->end(); it != itEnd; ++it)
            {
                (*it)->~T();
                AllocatorImpl::InternalInstance()->Free(*it, ALLOCATION_TYPE_DEFAULT);
            }

            mList->~ItemList();
            AllocatorImpl::InternalInstance()->Free(mList, ALLOCATION_TYPE_DEFAULT);
            mList = NULL;
        }
    }

    // 0x832AAD60: ConnectionListContainer<AccountCountryListItem>
    // 0x832AB410: ConnectionListContainer<plasma_eastl::basic_string<char> >
    void Add(const T *item)
    {
        FESL_VERIFY(mList != NULL);
        if (mList == NULL)
            Allocate(0);
        T *copyItem = (T *)AllocatorImpl::InternalInstance()->Alloc(sizeof(T), ALLOCATION_TYPE_DEFAULT);
        new (copyItem) T();
        *copyItem = *item;
        mList->push_back(copyItem);
    }

    // 0x832AAEC0: ConnectionListContainer<AccountCountryListItem>
    // 0x832AB560: ConnectionListContainer<plasma_eastl::basic_string<char> >
    const T *GetByIndex(int i) const
    {
        return (*mList)[i];
    }

    // 0x832AAF00: ConnectionListContainer<AccountCountryListItem>
    // 0x832AB5A0: ConnectionListContainer<plasma_eastl::basic_string<char> >
    int GetCount() const
    {
        return (mList != NULL) ? mList->size() : 0;
    }

    // 0x832AAF68: ConnectionListContainer<AccountCountryListItem>
    void InsertItemAtIndex(const T *item, int index)
    {
        if (mList == NULL)
            return;

        T *copyItem = (T *)AllocatorImpl::InternalInstance()->Alloc(sizeof(T), ALLOCATION_TYPE_DEFAULT);
        new (copyItem) T();
        *copyItem = *item;
        mList->insert(mList->begin() + index, copyItem);
    }

    // 0x832AB098: ConnectionListContainer<AccountCountryListItem>
    void RemoveItemAtIndex(int index)
    {
        if (mList == NULL)
            return;

        if ((index >= GetCount()) || (index < 0))
        {
            FESL_VERIFY(false && "index >= GetCount() || index < 0");
            return;
        }

        const T *elem = GetByIndex(index);
        mList->erase(mList->begin() + index);
        AllocatorImpl::InternalInstance()->Free((void *)elem, ALLOCATION_TYPE_DEFAULT);
    }
};

/// The account creation country list (CreateAccountCountryList) over a ConnectionListContainer of the
/// countries, with the age checks of a country (RequiresParentalEmail, CheckAgeRestriction).
class CreateAccountCountryListImpl : public CreateAccountCountryList, public HeapStore, public ConnectionListContainer<AccountCountryListItem>
{
public:
    // 0x832A6F40
    virtual unsigned int GetCount() const
    {
        return ConnectionListContainer<AccountCountryListItem>::GetCount();
    }

    // 0x832A6F78
    virtual const AccountCountryListItem *GetByIndex(unsigned int index) const
    {
        return ConnectionListContainer<AccountCountryListItem>::GetByIndex(index);
    }

    virtual bool RequiresParentalEmail(const char *iso, int dobDay, int dobMonth, int dobYear) const;

    virtual bool CheckAgeRestriction(const char *iso, int dobDay, int dobMonth, int dobYear) const;

    virtual void MoveCountryToIndex(const char *iso, unsigned int newIndex);

private:
    const AccountCountryListItem *GetCountry(const char *iso) const;

    bool AgeCheck(int ageLimit, int dobDay, int dobMonth, int dobYear) const;
};

/// The suggested account names (CreateAccountSuggestedNameList) over a ConnectionListContainer of strings.
class CreateAccountSuggestedNameListImpl : public CreateAccountSuggestedNameList, public HeapStore, public ConnectionListContainer<plasma_eastl::basic_string<char,plasma_eastl::allocator> >
{
public:
    // 0x832A7008
    virtual int GetCount() const
    {
        return ConnectionListContainer<plasma_eastl::basic_string<char,plasma_eastl::allocator> >::GetCount();
    }

    // 0x832A7040
    virtual const char *GetByIndex(int index) const
    {
        return ConnectionListContainer<plasma_eastl::basic_string<char,plasma_eastl::allocator> >::GetByIndex(index)->c_str();
    }
};

/// The sub-account names of the account (SubAccountList) over a ConnectionListContainer of strings.
class SubAccountListImpl : public SubAccountList, public HeapStore, public ConnectionListContainer<plasma_eastl::basic_string<char,plasma_eastl::allocator> >
{
public:
    // 0x832A70D0
    virtual int GetCount() const
    {
        return ConnectionListContainer<plasma_eastl::basic_string<char,plasma_eastl::allocator> >::GetCount();
    }

    // 0x832A7108
    virtual const char *GetByIndex(int index) const
    {
        return ConnectionListContainer<plasma_eastl::basic_string<char,plasma_eastl::allocator> >::GetByIndex(index)->c_str();
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_CONNECTIONLISTS_H
