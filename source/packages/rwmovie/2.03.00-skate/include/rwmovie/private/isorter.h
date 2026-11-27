// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::ISorter: interface of the sorters of rwmovie lists.

#ifndef RWMOVIE_PRIVATE_ISORTER_H
#define RWMOVIE_PRIVATE_ISORTER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {

class IComparator;

/// Interface of a sorter of an array of elements (IList::Sort hands one in), ordering them with an IComparator.
class ISorter
{
public:
    virtual int Sort(void *elements, const unsigned int count, const unsigned int elementSize, IComparator *comparator) = 0;

    virtual ~ISorter();
};

} // namespace rw

#endif // RWMOVIE_PRIVATE_ISORTER_H
