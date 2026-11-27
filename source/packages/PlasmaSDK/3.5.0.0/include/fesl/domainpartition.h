// (c) Electronic Arts. All Rights Reserved.


/// \file
/// Fesl::DomainPartition: the domain partition of a title on the Fesl servers.

#ifndef FESL_DOMAINPARTITION_H
#define FESL_DOMAINPARTITION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {


class Transaction;

/// A domain partition (103 bytes): domain, sub-domain and key, each up to 32 characters, written as the
/// string "/domain/subDomain/key" and sent in transactions as domainPartition.domain/subDomain/key.
class DomainPartition
{
    char mDomain[33];
    char mSubDomain[33];
    char mKey[33];

public:
    /**
      \brief Reads domainPartition.domain/subDomain/key from a transaction.
    */
    static void DecodeDomainPartititonFromTxn(DomainPartition *domainPartition, const Transaction *ft);

    /**
      \brief Writes domainPartition.domain/subDomain/key into a transaction.
    */
    static void EncodeDomainPartitionToTxn(Transaction *ft, const DomainPartition *domainPartition);

    /**
      \brief Transaction space the three encoded fields take.
    */
    static unsigned int GetEncodedDomainPartitionSize() { return 180; }  // 0x83259530









    /**
      \brief Builds a domain partition from its three components.
      \param domain     The domain (at most 32 characters are kept).
      \param subDomain  The sub-domain (likewise).
      \param key        The key (likewise).
    */
    DomainPartition(const char *domain, const char *subDomain, const char *key);









    /**
      \brief Builds a domain partition from its string form.
      \param domainPartitionString  "/domain/subDomain/key".
    */
    DomainPartition(const char *domainPartitionString = "");  // the default: PlayNowServiceImpl::PartitionFunctorMapItem's implicit constructor passes ""









    /**
      \brief Replaces the domain partition with one parsed from its string form.
      \param domainPartitionString  "/domain/subDomain/key".
    */
    void SetDomainPartition(const char *domainPartitionString);









    /**
      \brief Writes the string form "/domain/subDomain/key".
      \param domainPartitionString  Receives the string.
    */
    void GetDomainPartitionString(char domainPartitionString[]) const;









    /**
      \brief Returns the domain.
    */
    const char *GetDomain() const { return mDomain; }  // 0x82CBD560







    /**
      \brief Sets the domain.
      \param domain  The domain (at most 32 characters are kept).
    */
    void SetDomain(const char *domain);







    /**
      \brief Returns the sub-domain.
    */
    const char *GetSubDomain() const { return mSubDomain; }  // 0x832600D0







    /**
      \brief Sets the sub-domain.
      \param subDomain  The sub-domain (at most 32 characters are kept).
    */
    void SetSubDomain(const char *subDomain);






    /**
      \brief Returns the key.
    */
    const char *GetKey() const { return mKey; }  // 0x83260100








    /**
      \brief Sets the key.
      \param key  The key (at most 32 characters are kept).
    */
    void SetKey(const char *key);








    /**
      \brief True when domain, sub-domain and key are all empty.
    */
    bool IsEmpty() const { return !HasDomain() && !HasSubDomain() && !HasKey(); }  // 0x83294750









    /**
      \brief True when a domain is set.
    */
    bool HasDomain() const { return mDomain[0] != 0; }  // 0x83260130









    /**
      \brief True when a sub-domain is set.
    */
    bool HasSubDomain() const { return mSubDomain[0] != 0; }  // 0x83260178









    /**
      \brief True when a key is set.
    */
    bool HasKey() const { return mKey[0] != 0; }  // 0x832601C0

    bool IsSameDomain(const DomainPartition *other) const;

    bool IsSameSubDomain(const DomainPartition *other) const;

    bool IsSameKey(const DomainPartition *other) const;

    bool operator==(const DomainPartition &rhs) const;

private:
    void Clear();
};

} // namespace Fesl

#endif // FESL_DOMAINPARTITION_H
