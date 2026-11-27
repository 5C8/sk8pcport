// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL utilities: pair, make_pair, and the key extraction policies use_self and use_first that
/// the set and map containers are built on.

#ifndef EASTL_UTILITY_H
#define EASTL_UTILITY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace eastl {

///////////////////////////////////////////////////////////////////////
// pair
///////////////////////////////////////////////////////////////////////

/// pair
///
/// Two values of any types, as first and second. The implicit copy constructor and assignment
/// are the right ones and so are not declared.
///
// Implicit members, stripped libraries: 0x83A518E0: pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> copy
// constructor, 0x83A51FB0: its destructor.
template <typename T1, typename T2>
struct pair
{
    typedef T1 first_type;
    typedef T2 second_type;

    T1 first;
    T2 second;

    pair();

    pair(const T1 &x);

    pair(const T1 &x, const T2 &y);

    template <typename U, typename V>
    pair(const pair<U, V> &p);
};

/// use_self
///
/// operator()(x) returns x itself: the key of a set's element is the element. The policy
/// counterpart of use_first.
///
template <typename T>
struct use_self
{
    typedef T result_type;

    // 0x82AD12A8: use_self<KDObjDist<Sk8::util::tListProxy<Sk8::LivingWorld::tRAINItemData> > >
    // 0x830E4B18: use_self<Attrib::TypeDesc> (stripped libraries)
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

    // 0x827FCE08: use_first<pair<Sk8::AIPath::AIPathID const ,Sk8::AIPath::AIPathAlias *> >
    const result_type &operator()(const Pair &x) const
        { return x.first; }
};

// 0x828417F0: pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>
template <typename T1, typename T2>
inline pair<T1, T2>::pair()
    : first(), second()     // value-initialized: pointers and numbers start at 0
{
}

// 0x82857750: pair<Util::FastString<36>,int>
template <typename T1, typename T2>
inline pair<T1, T2>::pair(const T1 &x)
    : first(x), second()
{
}

// 0x827FBF58: pair<Sk8::AIPath::AIPathID const ,Sk8::AIPath::AIPathAlias *>
// 0x830E4BB8: pair<rbtree_iterator<Attrib::TypeDesc,Attrib::TypeDesc const *,Attrib::TypeDesc const &>,bool>, 0x83A51430: pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> (stripped libraries)
template <typename T1, typename T2>
inline pair<T1, T2>::pair(const T1 &x, const T2 &y)
    : first(x), second(y)
{
}

/// Converts from a pair of other types, such as pair<Key, T> to a map's pair<const Key, T>.
// 0x8282BA90: pair<Util::FastString<36> const ,float> from pair<Util::FastString<36>,float>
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
// 0x8284FF18: pair<Util::FastString<36>,int>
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
// 0x82830F38: make_pair<Util::FastString<36>,float>
template <typename T1, typename T2>
inline pair<T1, T2> make_pair(T1 a, T2 b)
{
    return pair<T1, T2>(a, b);
}

} // namespace eastl

#endif // EASTL_UTILITY_H
