// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A simple two-dimensional table of bits (rw::BitTable), used e.g. as the collision culling table
/// of a physics assembly.
///
/// Written as the reference (rwcollision_volumes 6.14 rw/collision/bittable.h, the later home of
/// the same class) where this version matches. The #line directives give the asserts the line
/// numbers the binary passes (their places in the original header).

#ifndef RW_CORE_BITTABLE_BITTABLE_H
#define RW_CORE_BITTABLE_BITTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/core/debug/debug.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core

/**
A BitTable is a 2-dimensional table of bits in which bits can be set and reset in (row, column)
coordinates. Run-on array allocation is used to place the bit table at the end of the struct.
*/
struct BitTable
{
    unsigned int m_rows;
    unsigned int m_columns;
    unsigned int m_arraySize;
    unsigned int m_array[1];

    /**
      \brief Constructs a bit table. Applications create bit tables by allocating memory and
      calling BitTable::Initialize rather than calling the constructor directly.
      \param rows     Number of rows in the table.
      \param columns  Number of columns in the table.
    */
    // 0x833ECB90
    BitTable(unsigned int rows, unsigned int columns)
    : m_rows(rows),
          m_columns(columns),
          m_arraySize((rows * columns + 31) >> 5)
    {
    }

    /**
      \brief Gets the resource descriptor describing the memory needed by a bit table.
      \param numRows  Number of rows in the table.
      \param numCols  Number of columns in the table.
      \return         The size (the three header words plus the bit words) and the alignment.
    */
    // 0x82A62FB8
    static ResourceDescriptor GetResourceDescriptor(unsigned int numRows, unsigned int numCols)
    {
        unsigned int size = (3 + (((numRows * numCols) + 31) >> 5)) * sizeof(unsigned int);
        return ResourceDescriptor(size, 4u);
    }

    static BitTable *Initialize(void *memPtr, unsigned int numRows, unsigned int numCols);

    static BitTable *Initialize(const Resource &resource, unsigned int numRows, unsigned int numCols);

    static unsigned int GetSize(unsigned int, unsigned int);

    static unsigned int GetAlignment(unsigned int, unsigned int);

    /**
      \brief Releases a bit table object. It does not free the memory the table was initialized
      with, so there is nothing to do.
      \param bitTable  The bit table.
    */
    // 0x82D0BA88
    static void Release(BitTable *bitTable)
    {
    }

    /**
      \brief Sets the identified bit to 1.
      \param row     Bit row location.
      \param column  Bit column location.
    */
    // 0x82A5F8D8
    void SetBit(unsigned int row, unsigned int column)
    {
#line 183
        rwASSERTM(row < m_rows && column < m_columns, ("Index out of range."));
        m_array[(row * m_columns + column) >> 5] |= 1 << ((row * m_columns + column) & 31);
    }

    /**
      \brief Sets the identified bit to 0.
      \param row     Bit row location.
      \param column  Bit column location.
    */
    // 0x82D06218
    void ClearBit(unsigned int row, unsigned int column)
    {
#line 200
        rwASSERTM(row < m_rows && column < m_columns, ("Index out of range."));
        m_array[(row * m_columns + column) >> 5] &= ~(1 << ((row * m_columns + column) & 31));
    }

    void SetBitValue(unsigned int, unsigned int, unsigned int, unsigned int);

    /**
      \brief Sets all the bits in the table to 0.
    */
    // 0x833ECBB0
    void ClearTable()
    {
        for (unsigned int i = 0; i < m_arraySize; i++)
        {
            m_array[i] = 0;
        }
    }

    /**
      \brief Gets the value of the identified bit.
      \param row     Bit row location.
      \param column  Bit column location.
      \return        0 or non-zero (the bit's mask).
    */
    // 0x82D06308
    unsigned int GetBit(unsigned int row, unsigned int column) const
    {
#line 264
        rwASSERTM(row < m_rows && column < m_columns, ("Index out of range."));
        return m_array[(row * m_columns + column) >> 5] & (1 << ((row * m_columns + column) & 31));
    }

    /**
      \brief Gets the number of rows in the table.
      \return Number of rows.
    */
    // 0x82D8D5E8
    unsigned int GetRowCount() const
    {
        return m_rows;
    }

    /**
      \brief Gets the number of columns in the table.
      \return Number of columns.
    */
    // 0x82D8D5F8
    unsigned int GetColumnCount() const
    {
        return m_columns;
    }

    static core::arena::SizeAndAlignment *Unfix(void *ptr, core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace rw

#endif // RW_CORE_BITTABLE_BITTABLE_H
