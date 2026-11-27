// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptTextFormatMembers: the perfect hash (gperf) of the TextFormat object's property names
/// (AptTextFormat::objectMemberLookup / objectMemberSet). Included once, by AptTextFormat.cpp.
/// Apt.lib shipped without debug info: the tables are the binary's (asso values 0x844AC908, word
/// list 0x844B3AD8); the code is gperf 2.7.2 C++ output as in Apt 3.02.02 AptTextFormatMembers.h
/// (same keys, 1, 6 and 8). Version 2.03 has no tracking property (16 names).

#ifndef APTOBJECT_APTTEXTFORMATMEMBERS_H
#define APTOBJECT_APTTEXTFORMATMEMBERS_H

#include <string.h>

/* C++ code produced by gperf version 2.7.2 */

/// A TextFormat property name and its number (AptTextFormat_* in AptTextFormat.cpp).
struct TextFormatMembers { char *szName; int nIndex; };

/// The lookup of a TextFormat property name.
class TextFormatMembersIndex
{
private:
  static inline unsigned int hash (const char *str, unsigned int len);
public:
  static struct TextFormatMembers *in_word_set (const char *str, unsigned int len);
};

static unsigned char TextFormatMembersIndex_asso_values[] =
{
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 10, 37, 37, 37,  0, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37,  5, 15, 10,
       0, 37, 10,  5, 37, 10, 37, 37,  0, 37,
       0,  0, 37, 37,  0,  0,  0,  0, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
      37, 37, 37, 37, 37, 37
};

// 0x839E62E0
inline unsigned int
TextFormatMembersIndex::hash (const char *str, unsigned int len)
{
  int hval = len;

  switch (hval)
    {
      default:
      case 8:
        hval += TextFormatMembersIndex_asso_values[(unsigned char)str[7]];
        //lint -fallthrough
      case 7:
      case 6:
        hval += TextFormatMembersIndex_asso_values[(unsigned char)str[5]];
        //lint -fallthrough
      case 5:
      case 4:
      case 3:
      case 2:
      case 1:
        hval += TextFormatMembersIndex_asso_values[(unsigned char)str[0]];
        break;
    }
  return hval;
}

// 0x839E6358
struct TextFormatMembers *
TextFormatMembersIndex::in_word_set (const char *str, unsigned int len)
{
  enum
    {
      TOTAL_KEYWORDS = 16,
      MIN_WORD_LENGTH = 3,
      MAX_WORD_LENGTH = 11,
      MIN_HASH_VALUE = 3,
      MAX_HASH_VALUE = 36
    };

  static struct TextFormatMembers wordlist[] =
    {
      {""}, {""}, {""},
      {"url",16},
      {"size",14},
      {""},
      {"target",13},
      {"leading",9},
      {"tabStops",12},
      {"underline",15},
      {"align",1},
      {"rightMargin",11},
      {""}, {""},
      {"font",6},
      {"color",5},
      {"indent",7},
      {""}, {""},
      {"bold",3},
      {"leftMargin",10},
      {"bullet",4},
      {""}, {""}, {""}, {""},
      {"italic",8},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {""},
      {"blockIndent",2}
    };

  if (len <= MAX_WORD_LENGTH && len >= MIN_WORD_LENGTH)
    {
      int key = hash (str, len);

      if (key <= MAX_HASH_VALUE && key >= 0)
        {
          const char *s = wordlist[key].szName;

          if (*str == *s && !strcmp (str + 1, s + 1))
            return &wordlist[key];
        }
    }
  return 0;
}

#endif // APTOBJECT_APTTEXTFORMATMEMBERS_H
