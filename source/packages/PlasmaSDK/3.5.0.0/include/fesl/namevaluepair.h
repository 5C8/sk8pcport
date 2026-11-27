// (c) Electronic Arts. All Rights Reserved.





/// \file
/// Fesl::NameValuePair: a value of type T with a name.




#ifndef FESL_NAMEVALUEPAIR_H
#define FESL_NAMEVALUEPAIR_H




#if defined _MSC_VER
    #pragma once
#endif





namespace Fesl {




/// A value of type T with a name; the name is a C string the pair points at and does not own.
/// The binary has the instances NameValuePair<const char *> and NameValuePair<int>.
template <typename T>
class NameValuePair
{
    const char *mName;
    T mValue;




public:
    /**
      \brief Returns the name.
    */
    // 0x832787C8: NameValuePair<char const *>
    const char *GetName() const
    {
        return mName;
    }





    /**
      \brief Returns the value.
    */
    // 0x832787F8: NameValuePair<char const *>
    const T &GetValue() const
    {
        return mValue;
    }






    /**
      \brief Sets the name.
      \param name  The new name (not copied).
    */
    // 0x82CC8FF8: NameValuePair<char const *>
    // 0x832AC090: NameValuePair<int>
    void SetName(const char *name)
    {
        mName = name;
    }





    /**
      \brief Sets the value.
      \param newValue  The new value.
    */
    // 0x82CC9008: NameValuePair<char const *>
    // 0x832AC0C0: NameValuePair<int>
    void SetValue(const T &newValue)
    {
        mValue = newValue;
    }







    /**
      \brief Sets the name and the value.
      \param name      The new name (not copied).
      \param newValue  The new value.
    */
    // 0x82CD21C0: NameValuePair<char const *>
    void Set(const char *name, const T &newValue)
    {
        mName = name;
        mValue = newValue;
    }
};

} // namespace Fesl

#endif // FESL_NAMEVALUEPAIR_H
