// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A utility class for an array of bits (flags) stored in 32-bit words, with bit iterators.
///
/// Written as the reference (rwcollision_volumes 6.14.00 rw/collision/bitarray.h, the later home of
/// this class) where this version matches. The #line directives give the asserts the line numbers
/// the binary passes (their places in the original header).

#ifndef RW_CORE_BITTABLE_BITARRAY_H
#define RW_CORE_BITTABLE_BITARRAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"

namespace rw {

/**
A utility class for storing an array of bits (or flags). The bits are stored in words.

Bits can be accessed through operator[] and modified via Set/Unset. Individual bits may also be
accessed through BitArray::Iterator and BitArray::ConstIterator, and the underlying words through
BitArray::WordIterator and BitArray::ConstWordIterator. The position of a bit referenced by an
iterator is obtained through BitArray::GetIndex.
*/
class BitArray
{
public:
    /// Base class for all BitArray iterators: a word pointer and a bit index within that word.
    class IteratorBase
    {
    protected:
        unsigned int *m_word;
        unsigned int m_bitIndex;

    public:
        /**
        \brief Construct an iterator from a word pointer and a bit index within the word.
        \param word      A pointer to a word in the array.
        \param bitIndex  The index of the bit within the word.
        */
        // 0x82D08448
        IteratorBase(unsigned int *word, unsigned int bitIndex)
            : m_word(word),
              m_bitIndex(bitIndex)
        {
        }

        /// Default constructor for an iterator.
        // 0x82D08440
        IteratorBase()
        {
        }

        /// Construct an iterator from another iterator.
        IteratorBase(const BitArray::IteratorBase &other)
            : m_word(other.m_word),
              m_bitIndex(other.m_bitIndex)
        {
        }

        /// Assign from another iterator.
        // 0x82D08460
        const BitArray::IteratorBase &operator=(const BitArray::IteratorBase &other)
        {
            m_word = other.m_word;
            m_bitIndex = other.m_bitIndex;
            return *this;
        }

        /// Compare two iterators for equality.
        // 0x82D08480
        unsigned int operator==(const BitArray::IteratorBase &other) const
        {
            return (m_word == other.m_word) && (m_bitIndex == other.m_bitIndex);
        }

        unsigned int operator!=(const BitArray::IteratorBase &) const;

        unsigned int operator<(const BitArray::IteratorBase &other) const;

        unsigned int operator>(const BitArray::IteratorBase &) const;

        /**
        \brief Compare two iterators.
        \return True if this iterator is greater than or equal to the other.
        */
        // 0x82D085C8
        unsigned int operator>=(const BitArray::IteratorBase &other) const
        {
            return !(*this < other);
        }

        unsigned int operator<=(const BitArray::IteratorBase &) const;

        unsigned int operator*() const;

        /**
        \brief While the iterator value is zero, advance it.
        \param end  The highest position to which the iterator can be advanced.
        \return     True if a one was found, false if end was reached (the iterator is then at end).
        */
        // 0x82D08620
        unsigned int FindOne(const BitArray::IteratorBase &end)
        {
#line 526
            rwASSERTM(m_bitIndex < BITS_PER_WORD, ("Iterator bit index not valid."));
            rwASSERTM(!(end < *this), ("Iterator position is past end."));
            unsigned int bit = (unsigned int)(1 << m_bitIndex);

            // The main loop performs only a single bit test, and avoids checking the word index, for speed.
            while (!(*m_word & bit))
            {
                bit *= 2;
                if (++m_bitIndex == BITS_PER_WORD)
                {
                    m_bitIndex = 0;
                    bit = 1;
                    do
                    {
                        if (++m_word > end.m_word)
                        {
                            operator=(end);     // *this = end
                            return 0;
                        }
                    }
                    while (*m_word == 0);

                    // This guards against the tricky (but common) case where the end bit is the first
                    // bit of an unused word one past the last used word.
                    if (operator==(end))
                    {
                        return 0;
                    }
                }
            }

            // This guards against the case where the last used word contains no set bits in the used
            // bits, but one or more set bits in the unused bits after that.
            if (operator>=(end))
            {
                operator=(end);     // *this = end
                return 0;
            }

            return 1;
        }

        /**
        \brief While the iterator value is one, advance it.
        \param end  The highest position to which the iterator can be advanced.
        \return     True if a zero was found, false if end was reached (the iterator is then at end).
        */
        // 0x83440928
        unsigned int FindZero(const BitArray::IteratorBase &end)
        {
#line 580
            rwASSERTM(m_bitIndex < BITS_PER_WORD, ("Iterator bit index not valid."));
            rwASSERTM(!(end < *this), ("Iterator position is past end."));
            unsigned int bit = (unsigned int)(1 << m_bitIndex);

            while (*m_word & bit)
            {
                bit *= 2;
                if (++m_bitIndex == BITS_PER_WORD)
                {
                    m_bitIndex = 0;
                    bit = 1;
                    do
                    {
                        if (++m_word > end.m_word)
                        {
                            operator=(end);     // *this = end
                            return 0;
                        }
                    }
                    while (*m_word == ~WordType(0));
                }
            }
            return operator<(end);      // *this < end
        }

    protected:
        // 0x82D08458
        ~IteratorBase()
        {
        }

        /// Move to the next bit.
        // 0x82D084B8
        void MoveToNextBit()
        {
#line 381
            rwASSERT(m_bitIndex < BITS_PER_WORD);
            if (++m_bitIndex == BITS_PER_WORD)
            {
                m_bitIndex = 0;
                ++m_word;
            }
        }

        void MoveForward(unsigned int);

        void MoveBackward(unsigned int);

    private:
        friend class BitArray;  // for BitArray::GetIndex(IteratorBase &)
    };

    typedef unsigned int WordType;
    /// Const iterator for iterating through the individual bits of a BitArray.
    class ConstIterator : public BitArray::IteratorBase
    {
    public:
        ConstIterator(const BitArray::IteratorBase &);

        /**
        \brief Construct an iterator from a word pointer and a bit index within the word.
        \param word      A pointer to a word in the array.
        \param bitIndex  The index of the bit within the word.
        */
        // 0x83440AE8
        ConstIterator(unsigned int *word, unsigned int bitIndex)
            : BitArray::IteratorBase(word, bitIndex)
        {
        }

        /// Default construct an iterator.
        // 0x83440AE0
        ConstIterator()
            : BitArray::IteratorBase()
        {
        }

        // 0x83440AF8
        ~ConstIterator()
        {
        }

        /// Assign from another iterator.
        // 0x83440B00
        const BitArray::ConstIterator &operator=(const BitArray::ConstIterator &other)
        {
            BitArray::IteratorBase::operator=(other);
            return *this;
        }

        /// Move this iterator to the next bit.
        // 0x83440B18
        BitArray::ConstIterator &operator++()
        {
            MoveToNextBit();
            return *this;
        }

        BitArray::ConstIterator operator+(unsigned int) const;

        BitArray::ConstIterator operator-(unsigned int) const;
    };

    /// Iterator for iterating through the individual bits of a BitArray.
    class Iterator : public BitArray::IteratorBase
    {
    public:
        /**
        \brief Construct an iterator from a word pointer and a bit index within the word.
        \param word      A pointer to a word in the array.
        \param bitIndex  The index of the bit within the word.
        */
        // 0x82D08868
        Iterator(unsigned int *word, unsigned int bitIndex)
            : BitArray::IteratorBase(word, bitIndex)
        {
        }

        /// Default constructor for an iterator.
        // 0x82D08860
        Iterator()
            : BitArray::IteratorBase()
        {
        }

        /// Construct an iterator from another iterator.
        Iterator(const BitArray::Iterator &other)
            : BitArray::IteratorBase(other)
        {
        }

        // 0x82D08878
        ~Iterator()
        {
        }

        /// Assign from another iterator.
        // 0x82D08880
        const BitArray::Iterator &operator=(const BitArray::Iterator &other)
        {
            BitArray::IteratorBase::operator=(other);
            return *this;
        }

        /// Move this iterator to the next bit.
        // 0x82D088A0
        BitArray::Iterator &operator++()
        {
            MoveToNextBit();
            return *this;
        }

        BitArray::Iterator operator+(unsigned int) const;

        BitArray::Iterator operator-(unsigned int) const;

        void Set() const;

        void Unset() const;
    };

    typedef const unsigned int *ConstWordIterator;
    typedef unsigned int *WordIterator;
    /// The word size of the array.
    enum MiscConstants
    {
        BITS_PER_WORD = 32,     ///< The number of bits stored in each word (a power of 2).
        WORD_SHIFT = 5,         ///< The right shift from a bit index to its word index (log2 of BITS_PER_WORD).
    };

private:
    unsigned int *m_data;
    unsigned int m_sizeInBits;
    unsigned int m_sizeInWords;

public:
    BitArray();

    ~BitArray();

    /**
    \brief Initialize the bit array.
    \param mem         An array of 32-bit words to hold the bit data.
    \param sizeInBits  The number of bits in the array.
    */
    // 0x83440B48
    void Initialize(unsigned int *mem, unsigned int sizeInBits)
    {
        m_data = mem;
        m_sizeInBits = sizeInBits;
        m_sizeInWords = (m_sizeInBits + (BITS_PER_WORD - 1)) >> WORD_SHIFT;
    }

    unsigned int GetSize() const;

    /**
    \brief Get the value of a bit.
    \param index  The index of the bit (index 0 is the lowest bit of the first word in the array).
    \return       True if the bit is set, false if it is clear.
    */
    // 0x82D088E0
    unsigned int operator[](unsigned int index) const
    {
#line 937
        rwASSERT(index < m_sizeInBits);
        return (m_data[index >> WORD_SHIFT] >> (index & (BITS_PER_WORD - 1))) & 1;
    }

    unsigned int at(unsigned int) const;

    /**
    \brief Set a bit to one.
    \param index  The index of the bit to set.
    */
    // 0x82D089A8
    void Set(unsigned int index)
    {
#line 968
        rwASSERT(index < m_sizeInBits);
        m_data[index >> WORD_SHIFT] |= (1 << (index & (BITS_PER_WORD - 1)));
    }

    /**
    \brief Clear a bit to zero.
    \param index  The index of the bit to clear.
    */
    // 0x82D08A78
    void Unset(unsigned int index)
    {
#line 983
        rwASSERT(index < m_sizeInBits);
        m_data[index >> WORD_SHIFT] &= ~(1 << (index & (BITS_PER_WORD - 1)));
    }

    void SetAll();

    /// Clear all bits to zero.
    // 0x82D08B48
    void UnsetAll()
    {
        WordType *pos = m_data, *last = m_data + m_sizeInWords;
        while (pos != last)
        {
            *pos++ = BitArray::WordType(0);
        }
    }

    /// Get an Iterator pointing to the start of the array.
    // 0x82D08B88
    BitArray::Iterator Begin()
    {
        return BitArray::Iterator(m_data, 0);
    }

    /// Get a ConstIterator pointing to the start of the array.
    // 0x83440B60
    BitArray::ConstIterator Begin() const
    {
        return BitArray::ConstIterator(m_data, 0);
    }

    /// Get an Iterator pointing to the end of the array.
    // 0x82D08BA8
    BitArray::Iterator End()
    {
        return BitArray::Iterator(m_data + (m_sizeInBits >> WORD_SHIFT), m_sizeInBits & (BITS_PER_WORD - 1));
    }

    /// Get a ConstIterator pointing to the end of the array.
    // 0x83440B78
    BitArray::ConstIterator End() const
    {
        return BitArray::ConstIterator(m_data + (m_sizeInBits >> WORD_SHIFT), m_sizeInBits & (BITS_PER_WORD - 1));
    }

    BitArray::Iterator GetIterator(unsigned int);

    /**
    \brief Get a ConstIterator for a particular bit.
    \param index  The bit index.
    \return       An iterator referencing the indexed bit.
    */
    // 0x83440B98
    BitArray::ConstIterator GetIterator(unsigned int index) const
    {
#line 1085
        rwASSERT(index < m_sizeInBits);
        return BitArray::ConstIterator(m_data + (index >> WORD_SHIFT), index & (BITS_PER_WORD - 1));
    }

    /// Get the index of the bit referenced by an iterator.
    // 0x82D08BD0
    unsigned int GetIndex(const BitArray::IteratorBase &iter) const
    {
        return static_cast<unsigned int>((iter.m_word - m_data) * BITS_PER_WORD + iter.m_bitIndex);
    }

    unsigned int *WordBegin();

    const unsigned int *WordBegin() const;

    unsigned int *WordEnd();

    const unsigned int *WordEnd() const;
};

/**
\brief Compare two iterators.
\return True if the first iterator is less than the second.
*/
// 0x82D08580
inline unsigned int BitArray::IteratorBase::operator<(const BitArray::IteratorBase &other) const
{
    return m_word < other.m_word || (m_word == other.m_word && m_bitIndex < other.m_bitIndex);
}

} // namespace rw

#endif // RW_CORE_BITTABLE_BITARRAY_H
