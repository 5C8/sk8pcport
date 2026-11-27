// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FeslDate, Fesl::FeslDateTime and Fesl::FeslDateRange: calendar dates ("MMM-DD-YYYY"), date-times
/// ("MMM-DD-YYYY HH:MM:SS", UTC) and ranges of them, with their comparisons.

#include "fesl/date.h"
#include "fesl/error.h"
#include "fesl/feslgeneral.h"
#include "fesl/internal/util.h"


#include <stdio.h>
#include <string.h>
#include <time.h>

namespace Fesl {

// FeslDateRange::mState: which ends of the range are set.
enum
{
    kRangeHasStart = 1,
    kRangeHasEnd = 2
};

// The year of FeslDate's default date (1-JAN-1970) and the first year SetYear accepts.
enum
{
    kDefaultYear = 1970,
    kMinYear = 1900
};

// struct tm counts years from 1900.
enum { kTmYearBase = 1900 };


/// Whether a year of the Gregorian calendar is a leap year.
// 0x83228030
static bool IsLeapYear(int year)
{
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}




// 0x83227E18
FeslDate::FeslDate() : mMonth(FESL_DATE_MONTH_JAN), mDay(1), mYear(kDefaultYear)
{
}
// 0x83227E78
int FeslDate::SetMonth(FeslDateMonth month)
{
    if (month > FESL_DATE_MONTH_ERROR_LOW && month < FESL_DATE_MONTH_ERROR_HIGH)
    {
        mMonth = (char)month;
        return ERR_OK;
    }
    return DATE_ERR_MONTH_OUT_OF_RANGE;
}
/// Sets the day, checked against the length of the current month (February by the current year).
// 0x83227ED8
int FeslDate::SetDay(char day)
{
    int maxMonthDay = 0;
    switch (mMonth)
    {
        case FESL_DATE_MONTH_FEB:
            // 29 days in leap years
            if (IsLeapYear(mYear))
            {
                maxMonthDay = 29;
            }
            else
            {
                maxMonthDay = 28;
            }
            break;

            // 30 days
        case FESL_DATE_MONTH_APR:
        case FESL_DATE_MONTH_JUN:
        case FESL_DATE_MONTH_SEP:
        case FESL_DATE_MONTH_NOV:
            maxMonthDay = 30;
            break;

            // 31 days
        case FESL_DATE_MONTH_JAN:
        case FESL_DATE_MONTH_MAR:
        case FESL_DATE_MONTH_MAY:
        case FESL_DATE_MONTH_JUL:
        case FESL_DATE_MONTH_AUG:
        case FESL_DATE_MONTH_OCT:
        case FESL_DATE_MONTH_DEC:
            maxMonthDay = 31;
            break;


        default:
            return DATE_ERR_MONTH_OUT_OF_RANGE;
    }

    if (day > 0 && day <= (char)maxMonthDay)
    {
        mDay = day;
        return ERR_OK;
    }
    else
    {
        return DATE_ERR_DAY_OUT_OF_RANGE;
    }
}
// 0x832280B0
int FeslDate::SetYear(short year)
{
    if (year >= kMinYear)
    {
        mYear = year;
        return ERR_OK;
    }
    else
    {
        return DATE_ERR_YEAR_OUT_OF_RANGE;
    }
}
// 0x83228108
int FeslDate::GetMonthFromStr(const char *monthStr, FeslDateMonth &month) const
{
    if (stricmp(monthStr, "JAN") == 0)
    {
        month = FESL_DATE_MONTH_JAN;
    }
    else if (stricmp(monthStr, "FEB") == 0)
    {
        month = FESL_DATE_MONTH_FEB;
    }
    else if (stricmp(monthStr, "MAR") == 0)
    {
        month = FESL_DATE_MONTH_MAR;
    }
    else if (stricmp(monthStr, "APR") == 0)
    {
        month = FESL_DATE_MONTH_APR;
    }
    else if (stricmp(monthStr, "MAY") == 0)
    {
        month = FESL_DATE_MONTH_MAY;
    }
    else if (stricmp(monthStr, "JUN") == 0)
    {
        month = FESL_DATE_MONTH_JUN;
    }
    else if (stricmp(monthStr, "JUL") == 0)
    {
        month = FESL_DATE_MONTH_JUL;
    }
    else if (stricmp(monthStr, "AUG") == 0)
    {
        month = FESL_DATE_MONTH_AUG;
    }
    else if (stricmp(monthStr, "SEP") == 0)
    {
        month = FESL_DATE_MONTH_SEP;
    }
    else if (stricmp(monthStr, "OCT") == 0)
    {
        month = FESL_DATE_MONTH_OCT;
    }
    else if (stricmp(monthStr, "NOV") == 0)
    {
        month = FESL_DATE_MONTH_NOV;
    }
    else if (stricmp(monthStr, "DEC") == 0)
    {
        month = FESL_DATE_MONTH_DEC;
    }
    else
    {
        return DATE_ERR_MONTH_OUT_OF_RANGE;
    }

    return ERR_OK;
}
// 0x83228328
const char *FeslDate::GetMonthAsString(const FeslDateMonth &month) const
{
    switch (month)
    {
        case FESL_DATE_MONTH_JAN:
            return "JAN";
        case FESL_DATE_MONTH_FEB:
            return "FEB";
        case FESL_DATE_MONTH_MAR:
            return "MAR";
        case FESL_DATE_MONTH_APR:
            return "APR";
        case FESL_DATE_MONTH_MAY:
            return "MAY";
        case FESL_DATE_MONTH_JUN:
            return "JUN";
        case FESL_DATE_MONTH_JUL:
            return "JUL";
        case FESL_DATE_MONTH_AUG:
            return "AUG";
        case FESL_DATE_MONTH_SEP:
            return "SEP";
        case FESL_DATE_MONTH_OCT:
            return "OCT";
        case FESL_DATE_MONTH_NOV:
            return "NOV";
        case FESL_DATE_MONTH_DEC:
            return "DEC";
    }

    // Not a month.



    return NULL;

}
// 0x83228468
int FeslDate::SetDate(FeslDateMonth month, char day, short year)
{
    int err = ERR_OK;

    err = SetMonth(month);
    if (err != ERR_OK)
    {
        return err;
    }
    // The year before the day: the day's range depends on it (February).
    err = SetYear(year);
    if (err != ERR_OK)
    {
        return err;
    }

    return SetDay(day);
}





/// Sets the date from a "MMM-DD-YYYY" string.
// 0x83228508
int FeslDate::SetDate(const char *date)
{
    int day, year;
    char monthStr[4] = { 0 };
    FeslDateMonth month;

    sscanf(date, "%3s-%02d-%4d", monthStr, &day, &year);

    int err = GetMonthFromStr(monthStr, month);
    if (err != ERR_OK)
    {
        return err;
    }

    return SetDate(month, (char)day, (short)year);
}
// 0x83228600
void FeslDate::SetToNow()
{
    time_t curSecs; struct tm *curTime;
    time(&curSecs);
    curTime = localtime(&curSecs);
    SetDate((FeslDateMonth)(curTime->tm_mon + 1), (char)curTime->tm_mday, (short)(curTime->tm_year + kTmYearBase));
}
// 0x832286F8
void FeslDate::ToString(char *buf, unsigned int bufSize) const
{
    _snprintf(buf, bufSize, "%3s-%d-%d", GetMonthAsString(GetMonth()), GetDay(), GetYear());
}




/// The date's Julian day number (days since 1 January 4713 BC), with March as the first month of the year
/// so the leap day comes last.
// 0x83228790
unsigned long FeslDate::GetDateAsJulianDay() const
{
    unsigned long c, ya, nTempMonth, nTempYear;
    nTempMonth = mMonth;
    nTempYear = mYear;

    if (nTempMonth > 2)
        nTempMonth -= 3;
    else
    {
        nTempMonth += 9;
        nTempYear--;
    }

    c = nTempYear / 100;
    ya = nTempYear - 100 * c;
    return ((146097 * c) >> 2) + ((1461 * ya) >> 2) + (153 * nTempMonth + 2) / 5 + mDay + 1721119;
}
// 0x832288A0
bool FeslDate::InRange(const FeslDateRange &range) const
{
    return range.OutsideRange(this) == FESL_DATERANGE_WITHIN;
}
// 0x832288E8
bool FeslDate::BeforeRange(const FeslDateRange &range) const
{
    return range.OutsideRange(this) < FESL_DATERANGE_WITHIN;
}
// 0x83228930
bool FeslDate::AfterRange(const FeslDateRange &range) const
{
    return range.OutsideRange(this) > FESL_DATERANGE_WITHIN;
}
// 0x83228998
bool operator==(const FeslDate &leftDate, const FeslDate &rightDate)
{
    // As the binary: the day is compared with the other date's month.

    return leftDate.mMonth == rightDate.mMonth && leftDate.mDay == rightDate.mMonth && leftDate.mYear == rightDate.mYear;
}
// 0x83228A38
bool operator!=(const FeslDate &leftDate, const FeslDate &rightDate)
{
    return !(leftDate == rightDate);
}
// 0x83228A80
bool operator<(const FeslDate &leftDate, const FeslDate &rightDate)
{
    if (leftDate.mYear < rightDate.mYear)
        return true;
    else if (leftDate.mYear == rightDate.mYear)
    {
        if (leftDate.mMonth < rightDate.mMonth)
            return true;
        else if (leftDate.mMonth == rightDate.mMonth)
        {
            if (leftDate.mDay < rightDate.mDay)
                return true;
        }
    }

    return false;
}
// 0x83228B60
bool operator<=(const FeslDate &leftDate, const FeslDate &rightDate)
{
    if (leftDate.mYear < rightDate.mYear)
        return true;
    else if (leftDate.mYear == rightDate.mYear)
    {
        if (leftDate.mMonth < rightDate.mMonth)
            return true;
        else if (leftDate.mMonth == rightDate.mMonth)
        {
            if (leftDate.mDay <= rightDate.mDay)
                return true;
        }
    }

    return false;
}
// 0x83228C40
bool operator>(const FeslDate &leftDate, const FeslDate &rightDate)
{
    if (leftDate.mYear > rightDate.mYear)
        return true;
    else if (leftDate.mYear == rightDate.mYear)
    {
        if (leftDate.mMonth > rightDate.mMonth)
            return true;
        else if (leftDate.mMonth == rightDate.mMonth)
        {
            if (leftDate.mDay > rightDate.mDay)
                return true;
        }
    }

    return false;
}
// 0x83228D20
bool operator>=(const FeslDate &leftDate, const FeslDate &rightDate)
{
    if (leftDate.mYear > rightDate.mYear)
        return true;
    else if (leftDate.mYear == rightDate.mYear)
    {
        if (leftDate.mMonth > rightDate.mMonth)
            return true;
        else if (leftDate.mMonth == rightDate.mMonth)
        {
            if (leftDate.mDay >= rightDate.mDay)
                return true;
        }
    }

    return false;
}
// 0x83228E00
const FeslDate &FeslDate::operator=(const FeslDate &rhs)
{
    mDay = rhs.mDay;
    mMonth = rhs.mMonth;
    mYear = rhs.mYear;
    return *this;
}






// 0x83228E60
FeslDateTime::FeslDateTime() : mHour(0), mMin(0), mSec(0)
{
}
// 0x83228EC8
int FeslDateTime::SetHour(char hour)
{
    if (hour >= 0 && hour <= 24)
    {
        mHour = hour;
        return ERR_OK;
    }

    return DATE_ERR_HOUR_OUT_OF_RANGE;
}
// 0x83228F28
int FeslDateTime::SetMin(char min)
{
    if (min >= 0 && min <= 59)
    {
        mMin = min;
        return ERR_OK;
    }

    return DATE_ERR_MINUTE_OUT_OF_RANGE;
}
// 0x83228F88
int FeslDateTime::SetSec(char sec)
{
    if (sec >= 0 && sec <= 59)
    {
        mSec = sec;
        return ERR_OK;
    }

    return DATE_ERR_SECOND_OUT_OF_RANGE;
}
// 0x83228FE8
int FeslDateTime::SetDate(FeslDateMonth month, char day, short year, char hour, char min, char sec)
{
    int err = FeslDate::SetDate(month, day, year);
    if (err != ERR_OK)
    {
        return err;
    }

    err = SetHour(hour);
    if (err != ERR_OK)
    {
        return err;
    }

    err = SetMin(min);
    if (err != ERR_OK)
    {
        return err;
    }

    return SetSec(sec);
}





/// Sets the date-time from a "MMM-DD-YYYY HH:MM:SS" string.
// 0x832290B8
int FeslDateTime::SetDate(const char *date)
{

    int day = 0;
    int year = 0;
    int hour = 0;
    int min = 0;
    int sec = 0;
    char monthStr[4] = { 0 };
    FeslDateMonth month;
    sscanf(date, "%3s-%02d-%4d %02d:%02d:%02d", monthStr, &day, &year, &hour, &min, &sec);


    int err = GetMonthFromStr(monthStr, month);
    if (err != ERR_OK)
    {
        return err;
    }

    // SetDate range-checks the parts.
    return SetDate(month, (char)day, (short)year, (char)hour, (char)min, (char)sec);
}




/// Sets the date-time from a time in seconds since 1970 (UTC); -1 when the time cannot be converted.
// 0x832291F8
int FeslDateTime::SetDate(__int64 timeInSeconds)
{
    struct tm *dateTime;

    // _gmtime64 takes the time by address.
    __time64_t secs = timeInSeconds;
    dateTime = _gmtime64(&secs);








    if (dateTime == NULL)
        return -1;


    SetDate((FeslDateMonth)(dateTime->tm_mon + 1), (char)dateTime->tm_mday, (short)(dateTime->tm_year + kTmYearBase), (char)dateTime->tm_hour, (char)dateTime->tm_min, (char)dateTime->tm_sec);

    return ERR_OK;
}


/// Sets the date-time to the current time.
// 0x832292D8
void FeslDateTime::SetToNow()
{
    __int64 curTime = Utilities::GetCurrentSeconds();
    SetDate(curTime);
}









/// The date-time as seconds since 1970 (UTC).
// 0x83229320
__int64 FeslDateTime::ConvertToSeconds() const
{
    struct tm dateTime;
    __int64 secs;

    dateTime.tm_year = mYear - kTmYearBase;
    dateTime.tm_mon = mMonth - 1;
    dateTime.tm_mday = mDay;
    dateTime.tm_hour = mHour;
    dateTime.tm_min = mMin;
    dateTime.tm_sec = mSec;
    dateTime.tm_isdst = 0;


    secs = _mkgmtime64(&dateTime);


















    return secs;
}




/// Seconds from now until the date-time (negative once it has passed).
// 0x83229400
__int64 FeslDateTime::GetCountdownSeconds() const
{
    __int64 curTime = Utilities::GetCurrentSeconds();
    __int64 thisTime = ConvertToSeconds();

    return thisTime - curTime;
}
// 0x83229460
void FeslDateTime::ToString(char *buf, unsigned int bufSize) const
{

    _snprintf(buf, bufSize, "%3s-%02d-%4d %02d:%02d:%02d UTC", GetMonthAsString(GetMonth()), GetDay(), GetYear(), GetHour(), GetMin(), GetSecond());
}
// 0x83229510
const FeslDateTime &FeslDateTime::operator=(const FeslDateTime &rhs)
{
    mMonth = rhs.mMonth;
    mDay = rhs.mDay;
    mYear = rhs.mYear;
    mHour = rhs.mHour;
    mMin = rhs.mMin;
    mSec = rhs.mSec;
    return *this;
}
// 0x832295A0
bool FeslDateTime::operator<(const FeslDateTime &rhs) const
{


    if (mYear < rhs.mYear)
    {
        return true;
    }
    else if (mYear == rhs.mYear)
    {
        if (mMonth < rhs.mMonth)
        {
            return true;
        }
        else if (mMonth == rhs.mMonth)
        {
            if (mDay < rhs.mDay)
            {
                return true;
            }
            else if (mDay == rhs.mDay)
            {
                if (mHour < rhs.mHour)
                {
                    return true;
                }
                else if (mHour == rhs.mHour)
                {
                    if (mMin < rhs.mMin)
                    {
                        return true;
                    }
                    else if (mMin == rhs.mMin)
                    {
                        return mSec < rhs.mSec;
                    }
                }
            }
        }
    }


    return false;
}

// 0x83229770
bool FeslDateTime::operator<=(const FeslDateTime &rhs) const
{


    if (mYear < rhs.mYear)
    {
        return true;
    }
    else if (mYear == rhs.mYear)
    {
        if (mMonth < rhs.mMonth)
        {
            return true;
        }
        else if (mMonth == rhs.mMonth)
        {
            if (mDay < rhs.mDay)
            {
                return true;
            }
            else if (mDay == rhs.mDay)
            {
                if (mHour < rhs.mHour)
                {
                    return true;
                }
                else if (mHour == rhs.mHour)
                {
                    if (mMin < rhs.mMin)
                    {
                        return true;
                    }
                    else if (mMin == rhs.mMin)
                    {
                        return mSec <= rhs.mSec;
                    }
                }
            }
        }
    }


    return false;
}

// 0x83229940
bool FeslDateTime::operator>(const FeslDateTime &rhs) const
{
    // As the binary: past the hours it skips the hour-equality and minute steps (equal minutes and a later
    // second also count as later, whatever the hours).
    if (mYear > rhs.mYear)
    {
        return true;
    }
    else if (mYear == rhs.mYear)
    {
        if (mMonth > rhs.mMonth)
        {
            return true;
        }
        else if (mMonth == rhs.mMonth)
        {
            if (mDay > rhs.mDay)
            {
                return true;
            }
            else if (mDay == rhs.mDay)
            {
                if (mHour > rhs.mHour)
                {
                    return true;
                }
                else if (mMin == rhs.mMin)
                {
                    if (mSec > rhs.mSec)
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

// 0x83229AA8
bool FeslDateTime::operator>=(const FeslDateTime &rhs) const
{
    // As the binary: the same missing steps as operator>.

    if (mYear > rhs.mYear)
    {
        return true;
    }
    else if (mYear == rhs.mYear)
    {
        if (mMonth > rhs.mMonth)
        {
            return true;
        }
        else if (mMonth == rhs.mMonth)
        {
            if (mDay > rhs.mDay)
            {
                return true;
            }
            else if (mDay == rhs.mDay)
            {
                if (mHour > rhs.mHour)
                {
                    return true;
                }
                else if (mMin == rhs.mMin)
                {
                    if (mSec >= rhs.mSec)
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}
// 0x83229C10
bool FeslDateTime::operator==(const FeslDateTime &rhs) const
{
    // Equal in every field.






    if (mYear == rhs.mYear && mMonth == rhs.mMonth && mDay == rhs.mDay && mHour == rhs.mHour && mMin == rhs.mMin && mSec == rhs.mSec)
    {
        return true;
    }

    return false;
}

// 0x83229CD8
bool FeslDateTime::operator!=(const FeslDateTime &rhs) const
{
    // Different in any field.






    if (mYear != rhs.mYear || mMonth != rhs.mMonth || mDay != rhs.mDay || mHour != rhs.mHour || mMin != rhs.mMin || mSec != rhs.mSec)
    {
        return true;
    }

    return false;
}


/// An open range (neither end set).
// 0x83229DA0
FeslDateRange::FeslDateRange() : mState(0)
{
}
// 0x83229DF0
FeslDateRange::FeslDateRange(const FeslDate *start, const FeslDate *end)
{
    SetStartDate(start);
    SetEndDate(end);
}
// 0x83229E58
FeslDateRange::FeslDateRange(const FeslDateTime *start, const FeslDateTime *end)
{
    SetStartDate(start);
    SetEndDate(end);
}
// 0x83229EC0
FeslDateRangeResult FeslDateRange::OutsideRange(const FeslDate *date) const
{
    if (date == NULL)
        return FESL_DATERANGE_ERROR;

    if ((mState & kRangeHasStart) && *date < mStart)
        return FESL_DATERANGE_BEFORE;

    if ((mState & kRangeHasEnd) && *date > mEnd)
        return FESL_DATERANGE_AFTER;

    return FESL_DATERANGE_WITHIN;
}
// 0x83229F80
void FeslDateRange::SetStartDate(const FeslDate *start)
{
    if (start == NULL)
    {

        mState &= ~kRangeHasStart;
    }
    else
    {

        mStart.SetDate(start->GetMonth(), start->GetDay(), start->GetYear(), 0, 0, 0);
        mState |= kRangeHasStart;
    }
}
// 0x8322A040
void FeslDateRange::SetStartDate(const FeslDateTime *start)
{
    if (start == NULL)
    {

        mState &= ~kRangeHasStart;
    }
    else
    {

        mStart = *start;
        mState |= kRangeHasStart;
    }
}
// 0x8322A0C0
const FeslDate *FeslDateRange::GetStartDate() const
{
    return &mStart;
}
// 0x8322A0F0
const FeslDateTime *FeslDateRange::GetStartDateTime() const
{
    return &mStart;
}
// 0x8322A120
void FeslDateRange::SetEndDate(const FeslDate *end)
{
    if (end == NULL)
    {

        mState &= ~kRangeHasEnd;
    }
    else
    {

        mEnd.SetDate(end->GetMonth(), end->GetDay(), end->GetYear(), 0, 0, 0);
        mState |= kRangeHasEnd;
    }
}
// 0x8322A1E0
void FeslDateRange::SetEndDate(const FeslDateTime *end)
{
    if (end == NULL)
    {

        mState &= ~kRangeHasEnd;
    }
    else
    {

        mEnd = *end;
        mState |= kRangeHasEnd;
    }
}
// 0x8322A260
const FeslDate *FeslDateRange::GetEndDate() const
{
    return &mEnd;
}
// 0x8322A290
const FeslDateTime *FeslDateRange::GetEndDateTime() const
{
    return &mEnd;
}
// 0x8322A2C0
bool operator==(const FeslDateRange &leftDateRange, const FeslDateRange &rightDateRange)
{
    bool compareStart = false;
    bool compareEnd = false;

    // Both or neither must have a start.
    if (leftDateRange.mState & kRangeHasStart)
    {
        if (rightDateRange.mState & kRangeHasStart)
            // both have one: compare them
            compareStart = true;
        else
            // only the left one
            return false;
    }
    else
    {
        if (rightDateRange.mState & kRangeHasStart)
            // only the right one
            return false;
    }

    // Both or neither must have an end.
    // (as for the start)


    if (leftDateRange.mState & kRangeHasEnd)
    {
        if (rightDateRange.mState & kRangeHasEnd)
            // both have one: compare them
            compareEnd = true;
        else
            // only the left one
            return false;
    }
    else
    {
        if (rightDateRange.mState & kRangeHasEnd)
            // only the right one
            return false;
    }

    // Compare the ends both have.



    if (compareStart == true && compareEnd == true)
    {
        // both ends
        return leftDateRange.mStart == rightDateRange.mStart && leftDateRange.mEnd == rightDateRange.mEnd;
    }
    else if (compareStart == true)
    {
        return leftDateRange.mStart == rightDateRange.mStart;
    }
    else if (compareEnd == true)
    {
        return leftDateRange.mEnd == rightDateRange.mEnd;
    }
    else
        // two open ranges
        return true;
}

} // namespace Fesl
