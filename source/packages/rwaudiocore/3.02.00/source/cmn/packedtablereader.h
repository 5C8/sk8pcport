// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PackedTableReader and PackedColumnReader: unpack a compressed four-column table row by row.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\packedtablereader.h, its PDB the classes' layouts (PackedColumnReader
/// 16 bytes, PackedTableReader 68); code and comments follow EAAudioCore's packedtablereader.h. Every member is
/// inline (map f i); the binary keeps out-of-line copies of all but UndiffSymbol, which is left out (Skate 2 PDB
/// only, no reference body).

#ifndef RW_AUDIO_CORE_PACKEDTABLEREADER_H
#define RW_AUDIO_CORE_PACKEDTABLEREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "unpackint.h"

namespace rw {
namespace audio {
namespace core {

class PackedTableReader;

/// One column of a packed table: a run-length coded stream of differences between consecutive values.
class PackedColumnReader
{
public:
    // 0x83147DE8
    PackedColumnReader() : mpTable(0), mPrevSymbol(0), mRunLengthRemaining(0), mIsLikeRun(false) {}

    // 0x83147E00
    void Init(PackedTableReader *pTable)
    {
        mpTable = pTable;
    }

    // returns the next symbol value in the column
    inline int GetNextValue();
private:
    inline void ReadRunInfo();
    inline void ReadSymbol();

    PackedTableReader *mpTable;
    // previous symbol value encoded into the stream
    int mPrevSymbol;
    // number of symbols left in the current run
    int mRunLengthRemaining;
    // true if the run contains like symbols
    bool mIsLikeRun;
};

/// A packed table of exactly four columns, read one row at a time without dynamic allocation.
class PackedTableReader
{
public:
    // 0x8316E2D8
    PackedTableReader() : mpPackedTableData(0) {}

    /**
      \brief Sets the compressed data that the table should use.
      \param columns  Number of columns (always 4).
      \param pData    The packed table.
    */
    // 0x83147E08
    void Init(int columns, void *pData)
    {
        mpPackedTableData = static_cast<char *>(pData);
        mColumn[0].Init(this);
        mColumn[1].Init(this);
        mColumn[2].Init(this);
        mColumn[3].Init(this);
    }

    // Unpacks a row of data from the packed table
    inline void UnpackNextRow(int *pColumnData);

private:
    friend class PackedColumnReader;
    // to avoid dynamic allocation only 4 columns are supported
    static const int mNumColumns = 4;

    // current pointer into the array of compressed data
    char *mpPackedTableData;
    // array of column readers
    PackedColumnReader mColumn[mNumColumns];
};

/**
  \brief Unpacks the next value of each column into an array.
  \param pColumnData  Receives the four values.
*/
// 0x8316E328
void PackedTableReader::UnpackNextRow(int *pColumnData)
{
    pColumnData[0] = mColumn[0].GetNextValue();
    pColumnData[1] = mColumn[1].GetNextValue();
    pColumnData[2] = mColumn[2].GetNextValue();
    pColumnData[3] = mColumn[3].GetNextValue();
}

/**
  \brief Reads the next run header: its length and whether its symbols are alike (one symbol repeated) or each
         read on its own.
*/
// 0x83147E20
void PackedColumnReader::ReadRunInfo()
{
    int symbol;
    int bytes = Unpack0::UnpackInt32(mpTable->mpPackedTableData, &symbol);
    mpTable->mpPackedTableData += bytes;

    // Runs are never length 0 so we add one to reconstitute them.
    mRunLengthRemaining = symbol + 1;
    mIsLikeRun = true;

    // if the sign bit indicates that a run of unlike symbols occurred
    if (symbol < 0)
    {
        // then make the opposite adjustment
        mIsLikeRun = false;
        mRunLengthRemaining = -symbol + 1;
    }
}

/**
  \brief Reads the next symbol difference and applies it to the previous symbol.
*/
// 0x83147E98
void PackedColumnReader::ReadSymbol()
{
    int symbolDiff;
    int bytes = Unpack0::UnpackInt32(mpTable->mpPackedTableData, &symbolDiff);
    mpTable->mpPackedTableData += bytes;
    mPrevSymbol += symbolDiff;
}

/**
  \brief Gets the next value of the column.
  \return  The value.
*/
// 0x83147EF0
int PackedColumnReader::GetNextValue()
{
    // if we've run out of RLE symbols
    if (mRunLengthRemaining <= 0)
    {
        // read the next RLE entry
        ReadRunInfo();

        // if a like run occurred, also read a symbol to update mPrevSymbol
        if (mIsLikeRun)
        {
            ReadSymbol();
        }
    }

    if (!mIsLikeRun)
    {
        ReadSymbol();
    }
    --mRunLengthRemaining;
    return mPrevSymbol;
}

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PACKEDTABLEREADER_H
