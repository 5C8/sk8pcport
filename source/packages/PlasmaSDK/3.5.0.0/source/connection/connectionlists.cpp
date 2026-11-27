// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CreateAccountCountryListImpl: the country list of account creation (lookup by ISO code, reordering, and the
/// age checks of a country's registration and parental control age limits against the server's date).

#include "fesl/hubsingle.h"
#include "fesl/internal/connection/connectionlists.h"

#include <string.h>

namespace Fesl {



/// Moves the country with the given ISO code to newIndex (nothing happens when the list has no such country).
// 0x8329F508
void CreateAccountCountryListImpl::MoveCountryToIndex(const char *iso, unsigned int newIndex)
{
    unsigned int index = 0;
    AccountCountryListItem newCountry;
    for (unsigned int i = 0; i < GetCount(); ++i)
    {
        const AccountCountryListItem *country = GetByIndex(i);
        if (strcmp(country->GetISOCode(), iso) == 0)
        {
            newCountry = *country;
            break;
        }
        ++index;
    }
    if (index < GetCount())
    {
        RemoveItemAtIndex(index);
    }
    else
    {
        // Not in the list.
        return;
    }

    // The country was taken out above; it goes back
    // in at its new place.
    InsertItemAtIndex(&newCountry, newIndex);


}
// 0x8329F660
const AccountCountryListItem *CreateAccountCountryListImpl::GetCountry(const char *iso) const
{
    for (unsigned int i = 0; i < GetCount(); ++i)
    {
        const AccountCountryListItem *country = GetByIndex(i);
        if (strcmp(country->GetISOCode(), iso) == 0)
            return country;
    }
    return NULL;
}
// 0x8329F730
bool CreateAccountCountryListImpl::AgeCheck(int ageLimit, int dobDay, int dobMonth, int dobYear) const
{
    Connection *con = HubSingle::ConnInstance();
    const FeslDateTime *curTime = con->GetServerTimeLocalTZ();

    int deltaYear = curTime->GetYear() - dobYear;
    int deltaMonth = curTime->GetMonth() - dobMonth;
    int deltaDay = curTime->GetDay() - dobDay;

    if (deltaYear < ageLimit)
    {
        return false;
    }
    else if (deltaYear == ageLimit)
    {
        // Exactly ageLimit years: not before the birthday.
        if (deltaMonth < 0)
            return false;
        else if (deltaMonth == 0 && deltaDay < 0)
            return false;
    }

    return true;
}
// 0x8329F858
bool CreateAccountCountryListImpl::RequiresParentalEmail(const char *iso, int dobDay, int dobMonth, int dobYear) const
{
    const AccountCountryListItem *country = GetCountry(iso);
    if (country == NULL)
        return false;

    return AgeCheck(country->GetParentalControlAgeLimit(), dobDay, dobMonth, dobYear);
}
/// Whether someone born on the given date is old enough to register in the country (false for an unknown country).
// 0x8329F8E0
bool CreateAccountCountryListImpl::CheckAgeRestriction(const char *iso, int dobDay, int dobMonth, int dobYear) const
{
    const AccountCountryListItem *country = GetCountry(iso);
    if (country == NULL)
        return false;

    return AgeCheck(country->GetRegistrationAgeLimit(), dobDay, dobMonth, dobYear);
}

} // namespace Fesl
