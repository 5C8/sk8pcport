// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptObjects: gperf perfect hash of the reserved ActionScript names (_root, this, _levelN, Math ...)
/// that AptValue::findChild resolves itself.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (tables read from its
/// .data), the Skate 2 PDB (source\apt\aptobjects.h) and the Apt 3.02.02 AptObjects.h, which is gperf
/// output; 2.03's word list has 38 names (no clearInterval, setInterval or AptUtil).

#ifndef _apt_gperf_generated_objects_h
#define _apt_gperf_generated_objects_h

#include <string.h>

/* C++ code produced by gperf (version 2.7.2 in Apt 3.02.02) */
/* Command-line (as Apt 3.02.02): gperf -t -K szName -E -D -L C++ -Z ObjectIndex -k 1,5,7 objects.gperf */

/// One reserved name and the index findChild switches on (the AptObject* constants of AptValue.cpp).
struct Objects { char *szName; int nIndex; };
/* maximum key range = 35, duplicates = 13 */

/// gperf lookup class of the reserved names.
class ObjectIndex
{
private:
  static inline unsigned int hash (const char *str, unsigned int len);
public:
  static struct Objects *in_word_set (const char *str, unsigned int len);
};

  static unsigned char ObjectIndex_asso_values[] =
    {
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38,  5,  0,
      15, 20, 25, 30, 23,  8, 13, 18, 38, 38,
      38, 38, 38, 38, 38,  0, 38, 38, 38, 38,
      38, 38, 38, 38, 38,  0, 38,  5, 38, 38,
      38, 38, 38,  0, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38,  0, 38,  0, 10, 38,
      38,  0, 38, 10, 38, 38, 38, 38,  0, 38,
       0, 38, 38, 38,  5, 25,  9, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
      38, 38, 38, 38, 38, 38
    };

// 0x839E8B48
inline unsigned int
ObjectIndex::hash (const char *str, unsigned int len)
{
  int hval = len;

  switch (hval)
    {
      default:
      case 7:
        hval += ObjectIndex_asso_values[(unsigned char)str[6]];
      case 6:
      case 5:
        hval += ObjectIndex_asso_values[(unsigned char)str[4]];
      case 4:
      case 3:
      case 2:
      case 1:
        hval += ObjectIndex_asso_values[(unsigned char)str[0]];
        break;
    }
  return hval;
}

// 0x839E8BB8
struct Objects *
ObjectIndex::in_word_set (const char *str, unsigned int len)
{
  enum
    {
      TOTAL_KEYWORDS = 38,
      MIN_WORD_LENGTH = 3,
      MAX_WORD_LENGTH = 14,
      MIN_HASH_VALUE = 3,
      MAX_HASH_VALUE = 37
    };

  static struct Objects wordlist[] =
    {
      {"Key", 4},
      {"Stage",37},
      {"String",36},
      {"_level1", 7},
      {"_level10",21},
      {"_level19",30},
      {"_level18",29},
      {"_level17",28},
      {"_level16",27},
      {"_level15",26},
      {"_level14",25},
      {"_level13",24},
      {"_level12",23},
      {"_level11",22},
      {"Math", 5},
      {"Mouse",20},
      {"extern",17},
      {"_level0", 6},
      {"this", 2},
      {"_root", 3},
      {"_level7",13},
      {"_parent",16},
      {"_global",19},
      {"AlternateInput",38},
      {"_level8",14},
      {"_level2", 8},
      {"_level20",31},
      {"_level24",35},
      {"_level23",34},
      {"_level22",33},
      {"_level21",32},
      {"_level9",15},
      {"_target", 1},
      {"_level3", 9},
      {"_level6",12},
      {"_level4",10},
      {"super",18},
      {"_level5",11}
    };

  static signed char lookup[] =
    {
       -1,  -1,  -1,   0,  -1,   1,   2,   3, -72,  14,
       15,  16,  17,  18,  19,  20,  21,  22,  -1,  23,
       24,  -1,  25, -67,  -1,  31,  32,  33, -12,  -5,
       34,  -1,  35, -34, -10,  36,  -1,  37
    };

  if (len <= MAX_WORD_LENGTH && len >= MIN_WORD_LENGTH)
    {
      int key = hash (str, len);

      if (key <= MAX_HASH_VALUE && key >= 0)
        {
          int index = lookup[key];

          if (index >= 0)
            {
              const char *s = wordlist[index].szName;

              if (*str == *s && !strcmp (str + 1, s + 1))
                return &wordlist[index];
            }
          else if (index < -TOTAL_KEYWORDS)
            {
              // A run of names with the same hash value: lookup[offset] is the run's start
              // (relative to the end of wordlist), -lookup[offset + 1] its length.
              int offset = - 1 - TOTAL_KEYWORDS - index;
              struct Objects *wordptr = &wordlist[TOTAL_KEYWORDS + lookup[offset]];
              struct Objects *wordendptr = wordptr + -lookup[offset + 1];

              while (wordptr < wordendptr)
                {
                  const char *s = wordptr->szName;

                  if (*str == *s && !strcmp (str + 1, s + 1))
                    return wordptr;
                  wordptr++;
                }
            }
        }
    }
  return 0;
}
#endif    // _apt_gperf_generated_objects_h
