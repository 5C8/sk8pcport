// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptSpriteMembers: the perfect hash (gperf) of the movie clip property and method names
/// (AptCIH::objectMemberLookup / objectMemberSet; the numbers are in AptSpriteMembersConsts.h).
/// Apt.lib shipped without debug info: the tables are the binary's (asso values 0x844AC608, word
/// list 0x844B3260); the code is gperf 2.7.2 C++ output as in Apt 3.02.02 AptSpriteMembers.cpp.
/// Version 2.03's table hashes characters 1, 2, 6 and 8 with unsigned short values and has no
/// duplicate list (3.02.02: -k 2,6,8 -D).

#include <string.h>

#include "_Apt.h"
#include "AptSpriteMembers.h"

static unsigned short SpriteMembersIndex_asso_values[] =
    {
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262,  15, 262,  45, 262,
       20,   0, 262,   0, 262, 262,  10,  10, 262, 262,
       15, 262, 262,   0,   0,  15, 262,   0, 262, 262,
      262, 262, 262, 262, 262,   0, 262,  20,  20,  10,
      115,   0,  35,  40,  30,  15, 262, 262,  90,  15,
        0,  50,   0,  35,  40,   0,  95,  15,   0,   5,
       30,  15,   0, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262, 262, 262, 262, 262,
      262, 262, 262, 262, 262, 262
    };

// 0x839E6050
unsigned int
SpriteMembersIndex::hash (const char *str, unsigned int len)
{
  int hval = len;

  switch (hval)
    {
      default:
      case 8:
        hval += SpriteMembersIndex_asso_values[(unsigned char)str[7]];
      case 7:
      case 6:
        hval += SpriteMembersIndex_asso_values[(unsigned char)str[5]];
      case 5:
      case 4:
      case 3:
      case 2:
        hval += SpriteMembersIndex_asso_values[(unsigned char)str[1]];
      case 1:
        hval += SpriteMembersIndex_asso_values[(unsigned char)str[0]];
        break;
    }
  return hval;
}

// 0x839E60E0
struct SpriteMembers *
SpriteMembersIndex::in_word_set (const char *str, unsigned int len)
{
  enum
    {
      TOTAL_KEYWORDS = 83,
      MIN_WORD_LENGTH = 2,
      MAX_WORD_LENGTH = 20,
      MIN_HASH_VALUE = 2,
      MAX_HASH_VALUE = 261
    };

  static struct SpriteMembers wordlist[] =
    {
      {""}, {""},
      {"_z",128},
      {""}, {""},
      {"_name",14},
      {"escape",28},
      {"setMask",122},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {""},
      {"_y",2},
      {""},
      {"_url",16},
      {"isNaN",26},
      {""},
      {"_ymouse",22},
      {""}, {""}, {""}, {""},
      {""},
      {"_visible",8},
      {"_skipeval",32},
      {""}, {""},
      {"_x",1},
      {""}, {""}, {""},
      {"extern",23},
      {"_xmouse",21},
      {""}, {""}, {""},
      {"_width",9},
      {""},
      {"unescape",27},
      {""},
      {"_focusrect",18},
      {"_alpha",7},
      {"_raster",30},
      {""}, {""}, {""}, {""},
      {"hitTest",118},
      {""}, {""},
      {"removeTextField",119},
      {"getURL",102},
      {"onPress",211},
      {""},
      {"onRelease",212},
      {"_yrotation",130},
      {"getNewTextFormat",123},
      {"onMouseWheel",218},
      {"setTextFormat",125},
      {"nextFrame",113},
      {"createTextField",114},
      {"onReleaseOutside",213},
      {"_height",10},
      {""}, {""}, {""},
      {"onMouseMove",209},
      {"onKeyUp",205},
      {"_quality",20},
      {"onMouseUp",210},
      {"_xrotation",129},
      {"onData",200},
      {""},
      {"getDepth",115},
      {""}, {""}, {""},
      {"onEnterFrame",203},
      {""}, {""},
      {"createEmptyMovieClip",116},
      {""},
      {"_renderflags",131},
      {""}, {""},
      {"onSetFocus",216},
      {""},
      {"Boolean",29},
      {""},
      {"play",107},
      {""}, {""},
      {"_highquality",17},
      {""},
      {"stop",110},
      {"onDragOver",202},
      {"gotoAndStop",104},
      {"_target",12},
      {"getTextFormat",124},
      {"prevFrame",108},
      {"removeMovieClip",109},
      {"onMouseDown",208},
      {""}, {""},
      {"onKeyDown",204},
      {"swapDepths",120},
      {""},
      {"_yscale",4},
      {""},
      {"onDragOut",201},
      {""},
      {"gotoAndPlay",103},
      {""},
      {"_currentframe",5},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {"_xscale",3},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {""}, {""},
      {"_framesloaded",13},
      {""}, {""}, {""}, {""},
      {"_soundbuftime",19},
      {""}, {""},
      {"setInterval",24},
      {""},
      {"getBytesTotal",112},
      {"getBytesLoaded",111},
      {"onRollOver",215},
      {"_rasterthreshold",31},
      {""},
      {"localToGlobal",127},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {""}, {""},
      {"onRollOut",214},
      {""}, {""}, {""}, {""},
      {"startDrag",126},
      {""},
      {"onLoad",207},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""},
      {"getBounds",117},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {"loadVariables",106},
      {""}, {""},
      {"unloadMovie",121},
      {""}, {""},
      {"_rotation",11},
      {""}, {""}, {""}, {""},
      {""}, {""},
      {"onKillFocus",206},
      {""}, {""}, {""}, {""},
      {"attachMovie",100},
      {""},
      {"clearInterval",25},
      {""}, {""}, {""}, {""},
      {""},
      {"loadMovie",105},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {"onUnload",217},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {""},
      {"_totalframes",6},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""},
      {"duplicateMovieClip",101},
      {""}, {""}, {""}, {""},
      {""}, {""}, {""},
      {"_droptarget",15}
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
