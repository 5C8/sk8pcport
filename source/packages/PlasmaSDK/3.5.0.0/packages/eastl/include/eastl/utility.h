// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): pair, make_pair, and the key extraction policies
/// use_self and use_first that the set and map containers are built on.
///
/// This EASTL is older than the game's (EASTL/utility.h), whose code this file otherwise shares:
/// pair has no constructor from a first value alone.

#ifndef PLASMA_EASTL_UTILITY_H
#define PLASMA_EASTL_UTILITY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace plasma_eastl {

/// use_self
///
/// operator()(x) returns x itself: the key of a set's element is the element. The policy
/// counterpart of use_first.
///
template <typename T>
struct use_self
{
    typedef T result_type;

    // 0x8334C2A8: use_self<int>
    const T &operator()(const T &x) const
        { return x; }
};

/// use_first
///
/// operator()(x) returns x.first: the key of a map's element (a pair). The same thing as the SGI
/// STL's select1st.
///
template <typename Pair>
struct use_first
{
    typedef typename Pair::first_type result_type;

    // 0x83280090: use_first<pair<int const ,Fesl::FSM::State *> > (and 4 more)
    const result_type &operator()(const Pair &x) const
        { return x.first; }
};

///////////////////////////////////////////////////////////////////////
// pair
///////////////////////////////////////////////////////////////////////

/// pair
///
/// Two values of any types, as first and second. The implicit copy constructor and assignment
/// are the right ones and so are not declared.
///
template <typename T1, typename T2>
struct pair
{
    typedef T1 first_type;
    typedef T2 second_type;

    T1 first;
    T2 second;

    pair();

    pair(const T1 &x, const T2 &y);

    template <typename U, typename V>
    pair(const pair<U, V> &p);
};

// 0x83282358: pair<fixed_string<char,64,1>,bool> (and 3 more)
template <typename T1, typename T2>
inline pair<T1, T2>::pair()
    : first(), second()     // value-initialized: pointers, numbers and bools start at 0
{
}

// 0x832810E0: pair<hashtable_iterator<pair<int const ,Fesl::FSM::State *>,0,0>,bool> (and 80 more)
template <typename T1, typename T2>
inline pair<T1, T2>::pair(const T1 &x, const T2 &y)
    : first(x), second(y)
{
}

/// Converts from a pair of other types, such as pair<Key, T> to a map's pair<const Key, T>.
// 0x8327EAA0: pair<int const ,Fesl::FSM::State *> from pair<int,Fesl::FSM::State *>
template <typename T1, typename T2>
template <typename U, typename V>
inline pair<T1, T2>::pair(const pair<U, V> &p)
    : first(p.first), second(p.second)
{
}

template <typename T1, typename T2>
inline bool operator==(const pair<T1, T2> &a, const pair<T1, T2> &b)
{
    return ((a.first == b.first) && (a.second == b.second));
}

/// Orders by first, then by second, using only operator< (the elements need no operator==).
// 0x83354F80: pair<int,int>
template <typename T1, typename T2>
inline bool operator<(const pair<T1, T2> &a, const pair<T1, T2> &b)
{
    return ((a.first < b.first) || (!(b.first < a.first) && (a.second < b.second)));
}

template <typename T1, typename T2>
inline bool operator!=(const pair<T1, T2> &a, const pair<T1, T2> &b)
{
    return !(a == b);
}

template <typename T1, typename T2>
inline bool operator>(const pair<T1, T2> &a, const pair<T1, T2> &b)
{
    return b < a;
}

template <typename T1, typename T2>
inline bool operator>=(const pair<T1, T2> &a, const pair<T1, T2> &b)
{
    return !(a < b);
}

template <typename T1, typename T2>
inline bool operator<=(const pair<T1, T2> &a, const pair<T1, T2> &b)
{
    return !(b < a);
}

/// make_pair
///
/// Makes a pair whose types are deduced from the arguments: make_pair(key, value) instead of
/// pair<Key, Value>(key, value). The arguments are taken by value, as in C++98.
///
template <typename T1, typename T2>
inline pair<T1, T2> make_pair(T1 a, T2 b)
{
    return pair<T1, T2>(a, b);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_UTILITY_H
