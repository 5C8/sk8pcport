// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::DomainPartition: a domain/sub-domain/key triple, its "/domain/subDomain/key" string and transaction form.

#include "fesl/domainpartition.h"
#include "fesl/debug.h"
#include "fesl/transaction.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>
namespace Fesl {

// 0x8322B170
void DomainPartition::DecodeDomainPartititonFromTxn(DomainPartition *domainPartition, const Transaction *ft)
{
    char domain[33] = "";
    char subDomain[33] = "";
    char key[33] = "";

    ft->GetString("domainPartition.domain", domain, sizeof(domain));
    ft->GetString("domainPartition.subDomain", subDomain, sizeof(subDomain));
    ft->GetString("domainPartition.Key", key, sizeof(key)); // (sic) "Key"; Encode writes "key"

    domainPartition->SetDomain(domain);
    domainPartition->SetSubDomain(subDomain);
    domainPartition->SetKey(key);
}

/// Adds domainPartition to a transaction (domainPartition.domain, .subDomain, .key).
// 0x8322B2B0
void DomainPartition::EncodeDomainPartitionToTxn(Transaction *ft, const DomainPartition *domainPartition)
{
    if (domainPartition == NULL)
    {
        FESL_VERIFY(domainPartition != NULL);
        return;
    }


    ft->AddString("domainPartition.domain", domainPartition->GetDomain());
    ft->AddString("domainPartition.subDomain", domainPartition->GetSubDomain());
    ft->AddString("domainPartition.key", domainPartition->GetKey());
}
// 0x8322B398
DomainPartition::DomainPartition(const char *domain, const char *subDomain, const char *key)
{
    Clear();


    if (domain == NULL || subDomain == NULL || key == NULL)
    {
        FESL_VERIFY(domain != NULL && subDomain != NULL && key != NULL);
        return;
    }

    SetDomain(domain);
    SetSubDomain(subDomain);
    SetKey(key);
}
// 0x8322B4A0
DomainPartition::DomainPartition(const char *domainPartitionString)
{
    SetDomainPartition(domainPartitionString);
}
// 0x8322B4E0
void DomainPartition::SetDomainPartition(const char *domainPartitionString)
{
    if (domainPartitionString == NULL || (domainPartitionString[0] != '/' && domainPartitionString[0] != '\0'))
    {
        FESL_VERIFY(false && "Cannot parse domainPartitionString.  String must begin with '/' or be empty.");
        return;
    }

    if (domainPartitionString[0] == '\0')
    {
        Clear();
        return;
    }

    char buffer[100];
    Utilities::StringCopy(buffer, sizeof(buffer), domainPartitionString);

    // Each missing component becomes empty.
    const char *domain = strtok(buffer, "/");
    if (domain == NULL)
        domain = "";


    const char *subDomain = strtok(NULL, "/");
    if (subDomain == NULL)
        subDomain = "";


    const char *key = strtok(NULL, "/");
    if (key == NULL)
        key = "";

    SetDomain(domain);
    SetSubDomain(subDomain);
    SetKey(key);
}
// 0x8322B680
void DomainPartition::Clear()
{

    mDomain[0] = '\0';
    mSubDomain[0] = '\0';
    mKey[0] = '\0';
}
// 0x8322B6C8
void DomainPartition::SetDomain(const char *domain)
{
    FESL_VERIFY(domain != NULL && strlen(domain) < sizeof(mDomain));
    Utilities::StringCopy(mDomain, sizeof(mDomain), domain);
}
// 0x8322B770
void DomainPartition::SetSubDomain(const char *subDomain)
{
    FESL_VERIFY(subDomain != NULL && strlen(subDomain) < sizeof(mSubDomain));
    Utilities::StringCopy(mSubDomain, sizeof(mSubDomain), subDomain);
}
// 0x8322B818
void DomainPartition::SetKey(const char *key)
{
    FESL_VERIFY(key != NULL && strlen(key) < sizeof(mKey));
    Utilities::StringCopy(mKey, sizeof(mKey), key);
}
// 0x8322B8C0
void DomainPartition::GetDomainPartitionString(char domainPartitionString[]) const
{
    char componentBuffer[34];
    domainPartitionString[0] = '\0';

    if (HasDomain())
    {
        sprintf(componentBuffer, "/%s", mDomain);
        strcat(domainPartitionString, componentBuffer);

        if (HasSubDomain())
        {
            sprintf(componentBuffer, "/%s", mSubDomain);
            strcat(domainPartitionString, componentBuffer);

            if (HasKey())
            {
                sprintf(componentBuffer, "/%s", mKey);
                strcat(domainPartitionString, componentBuffer);
            }
        }
    }
}
// 0x8322B9C0
bool DomainPartition::operator==(const DomainPartition &rhs) const
{
    return IsSameDomain(&rhs) && IsSameSubDomain(&rhs) && IsSameKey(&rhs);
}
// 0x8322BA60
bool DomainPartition::IsSameDomain(const DomainPartition *other) const
{
    return stricmp(mDomain, other->mDomain) == 0;
}
// 0x8322BAA8
bool DomainPartition::IsSameSubDomain(const DomainPartition *other) const
{
    return stricmp(mSubDomain, other->mSubDomain) == 0;
}
// 0x8322BAF8
bool DomainPartition::IsSameKey(const DomainPartition *other) const
{
    return stricmp(mKey, other->mKey) == 0;
}

} // namespace Fesl
