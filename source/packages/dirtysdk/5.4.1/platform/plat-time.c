// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock platform time functions: the current time in seconds, the timezone offset, and
/// conversions between epoch seconds, struct tm and the textual date formats of RFC 822/1123 and
/// asctime.

#include <string.h>
#include <time.h>

#include "platform.h"

/*** Public Functions *************************************************************************/

/**
  \brief Return the current time in seconds.
  \return  Number of elapsed seconds since Jan 1, 1970 (low 32 bits).
*/
// 0x832145D8
unsigned int ds_timeinsecs(void)
{
    return((unsigned int)time(NULL));
}

/**
  \brief Return the current system timezone as its offset from GMT in seconds (calculated once;
         the daylight savings time of the moment it was calculated is included).
  \return  The timezone offset in seconds.
*/
// 0x83214638
unsigned int ds_timezone(void)
{
    time_t iGmt, iLoc;
    static int iZone = -1;

    // just calc the timezone one time
    if (iZone == -1)
    {
        time_t uTime = time(0);
        struct tm *pTm;

        // convert to gmt time
        pTm = gmtime(&uTime);
        iGmt = (unsigned int)mktime(pTm);

        // convert to local time
        pTm = localtime(&uTime);
        iLoc = (unsigned int)mktime(pTm);

        // calculate timezone difference
        iZone = (int)(iLoc - iGmt);
    }

    // return the timezone offset in seconds
    return(iZone);
}

/**
  \brief Convert elapsed seconds to discrete time components (tm_wday is not set).
  \param tm    [out] The time components.
  \param elap  Seconds since Jan 1, 1970.
  \return      tm.
*/
// 0x832147A8
struct tm *ds_secstotime(struct tm *tm, unsigned int elap)
{
    int year, leap, next, days, secs;
    const int *mon;

    // table to find days per month
    static const int dayspermonth[24] = {
        31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, // leap
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31  // norm
    };

    // divide out secs within day and days
    // (we ignore leap-seconds cause it requires tables and nasty stuff)
    days = elap / (24*60*60);
    secs = elap % (24*60*60);

    // store the time info
    tm->tm_sec = secs % 60;
    secs /= 60;
    tm->tm_min = secs % 60;
    secs /= 60;
    tm->tm_hour = secs;

    // determine what year we are in
    for (year = 1970;; year = next) {
        // calc the length of the year in days
        leap = (((year & 3) == 0) && (((year % 100 != 0) || ((year % 400) == 0))) ? 366 : 365);
        // see if date is within this year
        if (days < leap)
            break;

        // estimate target year assuming every year is a leap year
        // (this may underestimate the year, but will never overestimate)
        next = year + (days / 366);

        // make sure year got changed and force if it did not
        // (can happen on dec 31 of non-leap year)
        if (next == year)
            ++next;

        // subtract out normal days/year
        days -= (next - year) * 365;
        // add in leap years from previous guess
        days += ((year-1)/4 - (year-1)/100 + (year-1)/400);
        // subtract out leap years since new guess
        days -= ((next-1)/4 - (next-1)/100 + (next-1)/400);
    }

    // save the year and day within year
    tm->tm_year = year - 1900;
    tm->tm_yday = days;

    // calc the month
    mon = dayspermonth + 12*(leap&1);
    for (tm->tm_mon = 0; days >= *mon; tm->tm_mon += 1)
        days -= *mon++;

    // save the days
    tm->tm_mday = days + 1;

    // clear dst
    tm->tm_isdst = 0;

    // return pointer to argument to make it closer to localtime()
    return(tm);
}

/**
  \brief Convert discrete time components to elapsed seconds.
  \param tm  The time components.
  \return    Zero=failure, else the seconds since Jan 1, 1970.
*/
// 0x83214AB0
unsigned int ds_timetosecs(const struct tm *tm)
{
    int res;
    struct tm cmp;
    unsigned int min, max, mid;

    /* do a binary search using ds_secstotime to encode prospective time_t values.
       though iterative, it requires a max of 32 iterations which is actually pretty
       good considering the complexity of the calculation (this allows all the
       time nastiness to remain in a single function). */
    for (min = 0, max = (unsigned)-1; min <= max; )
    {
        /* test at midpoint -- since these are large unsigned values, they can overflow
           in the (min+max)/2 case hense the individual divide and lost bit recovery */
        mid = (min/2)+(max/2)+(min&max&1);

        // do the time conversion
        ds_secstotime(&cmp, mid);

        // do the compare
        if ((res = (cmp.tm_year - tm->tm_year)) == 0) {
            if ((res = (cmp.tm_mon - tm->tm_mon)) == 0) {
                if ((res = (cmp.tm_mday - tm->tm_mday)) == 0) {
                    if ((res = (cmp.tm_hour - tm->tm_hour)) == 0) {
                        if ((res = (cmp.tm_min - tm->tm_min)) == 0) {
                            if ((res = (cmp.tm_sec - tm->tm_sec)) == 0) {
                                // got an exact match!
                                break;
                            }
                        }
                    }
                }
            }
        }

        // force break once min/max converge (cannot do this within for condition as res will not be setup correctly)
        if (min == max)
            break;

        // narrow the search range
        if (res > 0)
            max = mid-1;
        else
            min = mid+1;
    }

    // return converted time or zero if failed
    return((res == 0) ? mid : 0);
}

/**
  \brief Convert a date in one of the common Internet or Unix formats (RFC 822/1123, asctime,
         mm/dd) to elapsed seconds.
  \param pStr  Textual date string.
  \return      Zero=failure, else the seconds since Jan 1, 1970.
*/
// 0x83214E00
unsigned int ds_strtotime(const char *pStr)
{
    int i;
    const char *s;
    struct tm tm;

    static const char *wday[] = {
        "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", NULL
    };
    static const char *month[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec", NULL
    };

    // reset the fields
    memset(&tm, -1, sizeof(tm));

    // skip past any white space
    while ((*pStr != 0) && (*pStr <= ' '))
    {
        pStr++;
    }

    // see if starts with day of week (RFC 822/1123, asctime)
    for (i = 0; (s=wday[i]) != 0; ++i)
    {
        if ((pStr[0] == s[0]) && (pStr[1] == s[1]) && (pStr[2] == s[2]))
        {
            tm.tm_wday = i;
            // skip name of weekday
            while ((*pStr != ',') && (*pStr != ' ') && (*pStr != 0))
                ++pStr;
            // skip the divider
            while ((*pStr == ',') || (*pStr == ' '))
                ++pStr;
            break;
        }
    }

    // check for mmm dd (asctime)
    if ((*pStr < '0') || (*pStr > '9'))
    {
        for (i = 0; (s=month[i]) != 0; ++i)
        {
            // look for a match
            if ((pStr[0] != s[0]) || (pStr[1] != s[1]) || (pStr[2] != s[2]))
                continue;
            // found the month
            tm.tm_mon = i;
            // skip to the digits
            while ((*pStr != 0) && ((*pStr < '0') || (*pStr > '9')))
                ++pStr;
            // get the day of month
            for (i = 0; ((*pStr >= '0') && (*pStr <= '9')); ++pStr)
                i = (i * 10) + (*pStr & 15);
            if (i > 0)
                tm.tm_mday = i;
            break;
        }
    }

    // check for dd mmm (RFC 822/1123)
    if ((tm.tm_mon < 0) && (pStr[0] >= '0') && (pStr[0] <= '9') &&
        ((pStr[1] > '@') || (pStr[2] > '@') || (pStr[3] > '@')))
    {
        // get the day
        for (i = 0; ((*pStr >= '0') && (*pStr <= '9')); ++pStr)
            i = (i * 10) + (*pStr & 15);
        tm.tm_mday = i;
        while (*pStr < '@')
            ++pStr;

        // get the month
        for (i = 0; (s=month[i]) != 0; ++i)
        {
            // look for a match
            if ((pStr[0] != s[0]) || (pStr[1] != s[1]) || (pStr[2] != s[2]))
                continue;
            tm.tm_mon = i;
            while ((*pStr != 0) && (*pStr != ' '))
                ++pStr;
            break;
        }
    }

    // check for xx/xx or xx/xx/xx (???); the month is stored as read (1-12, not 0-11)
    if ((*pStr >= '0') && (*pStr <= '9') && (tm.tm_mon < 0))
    {
        // get the month
        for (i = 0; ((*pStr >= '0') && (*pStr <= '9')); ++pStr)
            i = (i * 10) + (*pStr & 15);
        tm.tm_mon = i;
        if (*pStr != 0)
            ++pStr;

        // get the day
        for (i = 0; ((*pStr >= '0') && (*pStr <= '9')); ++pStr)
            i = (i * 10) + (*pStr & 15);
        tm.tm_mday = i;
        if (*pStr != 0)
            ++pStr;
    }

    // check for year (RFC 822/1123)
    while ((*pStr != 0) && ((*pStr < '0') || (*pStr > '9')))
        ++pStr;

    // see if the year is here
    if ((pStr[0] >= '0') && (pStr[0] <= '9') && (pStr[1] != ':') && (pStr[2] != ':'))
    {
        for (i = 0; ((*pStr >= '0') && (*pStr <= '9')); ++pStr)
            i = (i * 10) + (*pStr & 15);
        if (i > 999)
            tm.tm_year = i;
        else if (i >= 50)
            tm.tm_year = 1900+i;
        else
            tm.tm_year = 2000+i;

        // find next digit sequence
        while ((*pStr != 0) && ((*pStr < '0') || (*pStr > '9')))
            ++pStr;
    }

    // save the hour (RFC 822/1123, asctime)
    if ((*pStr >= '0') && (*pStr <= '9'))
    {
        i = (*pStr++ & 15);
        if ((*pStr >= '0') && (*pStr <= '9'))
            i = (i * 10) + (*pStr++ & 15);
        tm.tm_hour = i;
        if (*pStr == ':')
            ++pStr;
    }

    // save the minute (RFC 822/1123, asctime)
    if ((*pStr >= '0') && (*pStr <= '9'))
    {
        i = (*pStr++ & 15);
        if ((*pStr >= '0') && (*pStr <= '9'))
            i = (i * 10) + (*pStr++ & 15);
        tm.tm_min = i;
        if (*pStr == ':')
            ++pStr;
    }

    // save the second (if present) (RFC 822/1123, asctime)
    if ((*pStr >= '0') && (*pStr <= '9'))
    {
        i = (*pStr++ & 15);
        if ((*pStr >= '0') && (*pStr <= '9'))
            i = (i * 10) + (*pStr++ & 15);
        tm.tm_sec = i;
    }

    // see if year is still remaining (asctime)
    if (tm.tm_year < 0)
    {
        // skip to any digits left (as written the test is never true, so nothing is skipped)
        while ((*pStr != 0) && (*pStr < '0') && (*pStr > '9'))
            ++pStr;
        for (i = 0; ((*pStr >= '0') && (*pStr <= '9')); ++pStr)
            i = (i * 10) + (*pStr & 15);
        if (i > 999)
            tm.tm_year = i;
    }

    // make year relative to 1900 (really dumb)
    if (tm.tm_year > 1900)
        tm.tm_year -= 1900;

    // convert from struct tm to unsigned int and return to caller
    return(ds_timetosecs(&tm));
}
