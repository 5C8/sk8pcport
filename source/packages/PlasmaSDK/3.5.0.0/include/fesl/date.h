// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FeslDate and Fesl::FeslDateTime: calendar dates and date-times of the FESL protocol.

#ifndef FESL_DATE_H
#define FESL_DATE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Months of a Fesl date (the two ERROR values bound the valid range).
enum FeslDateMonth
{
    FESL_DATE_MONTH_ERROR_LOW = 0,
    FESL_DATE_MONTH_JAN = 1,
    FESL_DATE_MONTH_FEB = 2,
    FESL_DATE_MONTH_MAR = 3,
    FESL_DATE_MONTH_APR = 4,
    FESL_DATE_MONTH_MAY = 5,
    FESL_DATE_MONTH_JUN = 6,
    FESL_DATE_MONTH_JUL = 7,
    FESL_DATE_MONTH_AUG = 8,
    FESL_DATE_MONTH_SEP = 9,
    FESL_DATE_MONTH_OCT = 10,
    FESL_DATE_MONTH_NOV = 11,
    FESL_DATE_MONTH_DEC = 12,
    FESL_DATE_MONTH_ERROR_HIGH = 13,
};

/// Where a date lies relative to a date range (FeslDateRange::OutsideRange in source/date.h).
enum FeslDateRangeResult
{
    FESL_DATERANGE_BEFORE = -1,
    FESL_DATERANGE_WITHIN = 0,
    FESL_DATERANGE_AFTER = 1,
    FESL_DATERANGE_ERROR = 2,
};

class FeslDateRange;

/// A calendar date (8 bytes: vtable, month 1..12, day, year), set from a string or from its parts
/// and compared with dates and ranges (FeslDateRange in source/date.h).
class FeslDate
{
protected:
    char mMonth;
    char mDay;
    short mYear;

public:
    FeslDate();

    // 0x827EE7C8
    virtual ~FeslDate()
    {
    }

    virtual int SetDate(const char *date);

    int SetDate(FeslDateMonth month, char day, short year);

    virtual void SetToNow();

    virtual void ToString(char *buf, unsigned int bufSize) const;

    unsigned long GetDateAsJulianDay() const;

    virtual bool InRange(const FeslDateRange &range) const;

    virtual bool BeforeRange(const FeslDateRange &range) const;

    virtual bool AfterRange(const FeslDateRange &range) const;

    FeslDateMonth GetMonth() const;

    // 0x8325FE10
    char GetDay() const
    {
        return mDay;
    }

    // 0x8325FE40
    short GetYear() const
    {
        return mYear;
    }

    const FeslDate &operator=(const FeslDate &rhs);

    // The comparisons (date.cpp) read the fields directly.
    friend bool operator==(const FeslDate &leftDate, const FeslDate &rightDate);
    friend bool operator<(const FeslDate &leftDate, const FeslDate &rightDate);
    friend bool operator<=(const FeslDate &leftDate, const FeslDate &rightDate);
    friend bool operator>(const FeslDate &leftDate, const FeslDate &rightDate);
    friend bool operator>=(const FeslDate &leftDate, const FeslDate &rightDate);

protected:
    int SetMonth(FeslDateMonth month);

    int SetDay(char day);

    int SetYear(short year);

    int GetMonthFromStr(const char *monthStr, FeslDateMonth &month) const;

    const char *GetMonthAsString(const FeslDateMonth &month) const;
};

/// A FeslDate with a time of day (hour, minute, second), convertible to and from a time in seconds
/// (SetDate(__int64), ConvertToSeconds) and ordered by the comparison operators.
class FeslDateTime : public FeslDate
{
protected:
    char mHour;
    char mMin;
    char mSec;

public:
    FeslDateTime();

    // 0x827EE840
    virtual ~FeslDateTime()
    {
    }

    int SetDate(__int64 timeInSeconds);

    virtual int SetDate(const char *date);

    int SetDate(FeslDateMonth month, char day, short year, char hour, char min, char sec);

    virtual void SetToNow();

    __int64 ConvertToSeconds() const;

    __int64 GetCountdownSeconds() const;

    virtual void ToString(char *buf, unsigned int bufSize) const;

    // 0x8325FE70
    char GetHour() const
    {
        return mHour;
    }

    // 0x8325FEA0
    char GetMin() const
    {
        return mMin;
    }

    // 0x8325FED0
    char GetSecond() const
    {
        return mSec;
    }

    const FeslDateTime &operator=(const FeslDateTime &rhs);

    bool operator<(const FeslDateTime &rhs) const;

    bool operator<=(const FeslDateTime &rhs) const;

    bool operator>(const FeslDateTime &rhs) const;

    bool operator>=(const FeslDateTime &rhs) const;

    bool operator==(const FeslDateTime &rhs) const;

    bool operator!=(const FeslDateTime &rhs) const;

protected:
    int SetHour(char hour);

    int SetMin(char min);

    int SetSec(char sec);
};

/// Range of dates (28 bytes): an optional start and end FeslDateTime (mState bit 0 and 1 say which are set) that can
/// also be set from a FeslDate; OutsideRange tells whether a date is before, within or after the range.
class FeslDateRange
{
    friend bool operator==(const FeslDateRange &leftDateRange, const FeslDateRange &rightDateRange);

    char mState;
    FeslDateTime mStart;
    FeslDateTime mEnd;

public:
    FeslDateRange(const FeslDateTime *start, const FeslDateTime *end);

    FeslDateRange(const FeslDate *start, const FeslDate *end);

    FeslDateRange();

    ~FeslDateRange();

    FeslDateRangeResult OutsideRange(const FeslDate *) const;

    void SetStartDate(const FeslDateTime *start);

    void SetStartDate(const FeslDate *start);

    void SetEndDate(const FeslDateTime *end);

    void SetEndDate(const FeslDate *end);

    const FeslDate *GetStartDate() const;

    const FeslDate *GetEndDate() const;

    const FeslDateTime *GetStartDateTime() const;

    const FeslDateTime *GetEndDateTime() const;
};

bool operator==(const FeslDate &leftDate, const FeslDate &rightDate);

bool operator!=(const FeslDate &leftDate, const FeslDate &rightDate);

bool operator>(const FeslDate &leftDate, const FeslDate &rightDate);

bool operator>=(const FeslDate &leftDate, const FeslDate &rightDate);

bool operator==(const FeslDateRange &leftDateRange, const FeslDateRange &rightDateRange);

// 0x8325FDD8
inline FeslDateMonth FeslDate::GetMonth() const
{
    return (FeslDateMonth)mMonth;
}

} // namespace Fesl

#endif // FESL_DATE_H
