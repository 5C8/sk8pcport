// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AssociationList, the interface of an association list (a user's friends or blocked players, or a
/// game-defined association) as the association manager hands it out.

#ifndef FESL_ASSOCIATIONMANAGER_ASSOCIATIONLIST_H
#define FESL_ASSOCIATIONMANAGER_ASSOCIATIONLIST_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class AssociationListType;
class Owner;

/// An association list (implemented by AssociationListImpl): the associates of one owner for one
/// AssociationListType, kept sorted by a compare function. Add, Delete, DeleteAll and Refresh are requests to the
/// association service; the AssociationManagerListener hears their outcome.
class AssociationList
{
public:
    // 0x83293EF0
    virtual ~AssociationList()
    {
    }

    virtual const Owner *GetOwner() const = 0;

    virtual const AssociationListType *GetType() const = 0;

    virtual void Add(const Owner *associates, unsigned int numAssociates) = 0;

    virtual void Delete(const Owner *associates, unsigned int numAssociates) = 0;

    virtual void DeleteAll() = 0;

    virtual void Refresh() = 0;

    virtual bool IsAssociate(const Owner *associate) const = 0;

    virtual int GetMaxSize() const = 0;

    virtual unsigned int GetCount() const = 0;

    virtual const Owner *GetByIndex(unsigned int index) const = 0;

    /// Orders two associates: true when a sorts before b.
    typedef bool (*SortCompareFunction)(const Owner &, const Owner &);

    virtual void SetSortCompareFunction(SortCompareFunction func) = 0;

    virtual SortCompareFunction GetSortCompareFunction() const = 0;

    virtual void Sort() = 0;

private:
    AssociationList &operator=(const AssociationList &);
};

} // namespace Fesl

#endif // FESL_ASSOCIATIONMANAGER_ASSOCIATIONLIST_H
