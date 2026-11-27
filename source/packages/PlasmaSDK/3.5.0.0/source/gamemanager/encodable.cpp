// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::DefaultEncoder, EncodingBuffer and DecodingBuffer: the game manager's packet data, integers packed
/// big-endian in 1 to 8 bytes (signed ones biased to unsigned), strings and binary blocks with a length.

#include "fesl/gamemanager/encodable.h"

#include "fesl/encodableinterface.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/theaterservice.h"   // EncodableErrors

#include <assert.h>
#include <stdio.h>
#include <string.h>

namespace Fesl {

// 0x83304980
DefaultEncoder::DefaultEncoder(unsigned int capacity)
{
    Initialize(capacity);
}
// 0x833049D0
DefaultEncoder::DefaultEncoder(const char *data, unsigned int dataLen)
{
    Initialize((char *)data, dataLen, false);
}
// 0x83304A28
DefaultEncoder::DefaultEncoder(char *data, unsigned int dataLen, bool copy)
{
    Initialize(data, dataLen, copy);
}
// 0x83304A88
DefaultEncoder::DefaultEncoder(DefaultEncoder *encodable, bool copy)
{
    if (encodable != NULL)
    {
        Initialize(encodable->GetData(), encodable->GetDataLen(), copy);
    }
    else
    {
        Initialize(0);
    }
}
// 0x83304B08
void DefaultEncoder::Reinitialize(unsigned int capacity)
{

    if (mpData != NULL && mOwnsMemory)
    {
        AllocatorImpl::InternalInstance()->Free(mpData, ALLOCATION_TYPE_DEFAULT);
    }

    Initialize(capacity);
}
// 0x83304B90
void DefaultEncoder::Initialize(unsigned int capacity)
{
    mpData = NULL;
    mOwnsMemory = false;

    mDataLen = 0;
    mPosition = 0;
    mCapacity = 0;
    mErrorCode = ENCODABLE_ERR_NONE;

    if (capacity > 0 && capacity < DEFAULT_BUFFER_SIZE)
    {
        mpData = mDefaultData;
        mCapacity = capacity;
        mOwnsMemory = false;
    }
    else if (capacity >= DEFAULT_BUFFER_SIZE)
    {
        // Too big for the built-in buffer.
        mpData = (char *)AllocatorImpl::InternalInstance()->Alloc(capacity, ALLOCATION_TYPE_DEFAULT);

        if (mpData == NULL)
        {
            mErrorCode = ENCODABLE_ERR_OUT_OF_MEMORY;   // no data block, capacity 0
            return;
        }
        mCapacity = capacity;
        mOwnsMemory = true;
    }
}
// 0x83304CC8
void DefaultEncoder::Reinitialize(char *data, unsigned int dataLen, bool copy)
{

    if (mpData != NULL && mOwnsMemory)
    {
        AllocatorImpl::InternalInstance()->Free(mpData, ALLOCATION_TYPE_DEFAULT);
    }

    Initialize(data, dataLen, copy);
}
// 0x83304D60
void DefaultEncoder::Initialize(char *data, unsigned int dataLen, bool copy)
{
    if (data == NULL)
    {
        Initialize(0);
    }
    else if (copy)
    {
        // A data block of its own (built-in or allocated) holding a copy of the data.
        Initialize(dataLen);

        memcpy(mpData, data, dataLen);
        mDataLen = dataLen;
    }
    else
    {
        Initialize(0);

        mpData = data;
        mDataLen = dataLen;
    }

    mCapacity = dataLen;   // also when data is NULL, with no data block (as the binary has it)
}
// 0x83304E18
DefaultEncoder::~DefaultEncoder()
{
    if (mpData != NULL && mOwnsMemory)
    {
        AllocatorImpl::InternalInstance()->Free(mpData, ALLOCATION_TYPE_DEFAULT);
        mpData = NULL;
    }
}

// 0x83304EB0
void DefaultEncoder::GetBinaryData(char *data, unsigned int numBytes) const
{

    if (numBytes == 0)
        return;

    if (ExceedsData(numBytes))
    {
        SetError(ENCODABLE_ERR_NO_DATA);
        return;
    }

    // Read from the current position, which moves past the bytes read.
    memcpy(data, mpData + mPosition, numBytes);
    mPosition += numBytes;
}
// 0x83304F48
int DefaultEncoder::ToBuffer(EncodingBuffer &buf) const
{

    buf.EncodeUint32(mDataLen);
    if (mDataLen > 0)
    {
        buf.EncodeBinary(mpData, mDataLen);
    }

    return buf.GetErrorCode();
}
// 0x83304FB8
int DefaultEncoder::FromBuffer(const DecodingBuffer &buf)
{

    unsigned int dataLen = 0;
    buf.DecodeUint32(dataLen);

    // The data follows its length; the buffer is moved past it first, so a length beyond the end
    // of the buffer is an error before anything is copied.


    unsigned int oldPos = buf.GetPosition();
    buf.SeekPosition(buf.GetPosition() + dataLen);
    if (buf.GetErrorCode() != 0)
    {
        // Truncated data.
        return buf.GetErrorCode();
    }


    const char *p = buf.GetData() + oldPos;
    Initialize((char *)p, dataLen, true);

    return buf.GetErrorCode();
}

// 0x833050A0
void DefaultEncoder::Resize(unsigned int capacity)
{
    if (mpData == NULL)
    {
        Initialize(capacity);
    }
    else
    if (mCapacity < DEFAULT_BUFFER_SIZE && capacity < DEFAULT_BUFFER_SIZE)
    {
        mCapacity = capacity;
    }
    else
    {
        char *data = NULL;

        data = (char *)AllocatorImpl::InternalInstance()->Alloc(capacity, ALLOCATION_TYPE_DEFAULT);

        if (data == NULL)
        {
            mErrorCode = ENCODABLE_ERR_OUT_OF_MEMORY;   // the old block stays
            return;
        }
        // Keep as much of the data as fits.
        memcpy(data, mpData, (mDataLen < capacity) ? mDataLen : capacity);

        AllocatorImpl::InternalInstance()->Free(mpData, ALLOCATION_TYPE_DEFAULT);

        mpData = data;
        mCapacity = capacity;

        if (mPosition > mCapacity)
        {
            mPosition = mCapacity;   // shrunk below the position
        }
    }
}
// 0x83305228
void DefaultEncoder::Reset()
{
    mDataLen = 0;
    mPosition = 0;
    mErrorCode = ENCODABLE_ERR_NONE;
}
// 0x83305270
void DefaultEncoder::SeekPosition(unsigned int position)
{
    if (position > mCapacity)
    {
        // Beyond the data block.

        mErrorCode = ENCODABLE_ERR_POS;
        return;
    }
    mPosition = position;
}
// 0x833052C8
void DefaultEncoder::SeekDataLen(unsigned int dataLen)
{
    if (dataLen > mCapacity)
    {
        // Beyond the data block.

        mErrorCode = ENCODABLE_ERR_POS;
        return;
    }
    mDataLen = dataLen;
}

// 0x83305320
void DefaultEncoder::PutIntegerData(unsigned __int64 in, unsigned int numBytes)
{


    if (ExceedsCapacity(numBytes))
    {
        mErrorCode = ENCODABLE_ERR_BUFFER_OVERRUN;
        return;
    }

    InternalEncode(in, numBytes, mpData, mPosition);



    if (mPosition > mDataLen)
        mDataLen = mPosition;

}


// 0x833053B8
void DefaultEncoder::PutBinaryData(const char *data, unsigned int dataLen)
{
    if (dataLen == 0)
        return;


    if (ExceedsCapacity(dataLen))
    {
        mErrorCode = ENCODABLE_ERR_BUFFER_OVERRUN;
        return;
    }


    memcpy(mpData + mPosition, data, dataLen);


    mPosition += dataLen;


    if (mPosition > mDataLen)
        mDataLen = mPosition;

}

// 0x83305478
void DefaultEncoder::InternalEncode(unsigned __int64 in, unsigned int numBytes, char *data, unsigned int &position)
{
    if (GetErrorCode() != 0)
        return;


    switch (numBytes)
    {
    case 8:
        data[position++] = (char)(in >> 56);
    case 7:
        data[position++] = (char)(in >> 48);
    case 6:
        data[position++] = (char)(in >> 40);
    case 5:
        data[position++] = (char)(in >> 32);
    case 4:
        data[position++] = (char)(in >> 24);
    case 3:
        data[position++] = (char)(in >> 16);
    case 2:
        data[position++] = (char)(in >> 8);
    case 1:
        data[position++] = (char)in;
    case 0:
        break;

    default:
        // At most 8 bytes.
        assert(false);
    }

}

// 0x833056B8
void DefaultEncoder::InternalDecode(unsigned __int64 &out, unsigned int numBytes, char *data, unsigned int &position)
{
    if (GetErrorCode() != 0)
        return;


    out = 0;

    switch (numBytes)
    {
    case 8:
        out |= (unsigned __int64)(unsigned char)data[position++] << 56;
    case 7:
        out |= (unsigned __int64)(unsigned char)data[position++] << 48;
    case 6:
        out |= (unsigned __int64)(unsigned char)data[position++] << 40;
    case 5:
        out |= (unsigned __int64)(unsigned char)data[position++] << 32;
    case 4:
        out |= (unsigned __int64)(unsigned char)data[position++] << 24;
    case 3:
        out |= (unsigned __int64)(unsigned char)data[position++] << 16;
    case 2:
        out |= (unsigned __int64)(unsigned char)data[position++] << 8;
    case 1:
        out |= (unsigned __int64)(unsigned char)data[position++];
    case 0:
        break;

    default:
        // At most 8 bytes.
        assert(false);
    }

}

// 0x83305980
void DefaultEncoder::GetIntegerData(unsigned __int64 &out, unsigned int numBytes)
{

    if (ExceedsData(numBytes))
    {
        mErrorCode = ENCODABLE_ERR_NO_DATA;
        return;
    }

    InternalDecode(out, numBytes, mpData, mPosition);
}
// 0x833059F0
void DefaultEncoder::ToStream(char *out)
{
    char *pos = out;

    pos += sprintf(pos, "capacity[%d] ", mCapacity);
    pos += sprintf(pos, "length[%d] ", mDataLen);
    pos += sprintf(pos, "position[%d] ", mPosition);

    char asciiDatum[17];
    asciiDatum[16] = '\0';
    for (unsigned int i = 0; i < mCapacity; i++)
    {
        unsigned char datum = mpData[i];
        char hexdigit1 = datum >> 4;
        char hexdigit2 = datum & 0xF;
        if (hexdigit1 <= 9)
        {
            hexdigit1 += '0';
        }
        else
        {
            hexdigit1 += 'a' - 10;
        }

        if (hexdigit2 <= 9)
        {
            hexdigit2 += '0';
        }
        else
        {
            hexdigit2 += 'a' - 10;
        }

        if (datum < 0x20)
        {
            asciiDatum[i % 16] = '.';
        }
        else if (datum > 0x7F)
        {
            asciiDatum[i % 16] = '.';
        }
        else
        {
            asciiDatum[i % 16] = datum;
        }

        // Two hex digits per byte, a space after every 4 bytes; after 16 the ASCII column, new line.
        pos += sprintf(pos, "%c%c%s%s%s%s",
                       hexdigit1,
                       hexdigit2,
                       (i % 4 == 3) ? " " : "",
                       (i % 16 == 15) ? " " : "",
                       (i % 16 == 15) ? asciiDatum : "",
                       (i % 16 == 15) ? "\n" : "");
    }

    pos += sprintf(pos, "\n");
}

// 0x83305D50
EncodingBuffer::EncodingBuffer(DefaultEncoder *buf) : mpEncoder(buf), mDefaultEncoder(0)
{
}


// 0x83305DB0
EncodingBuffer::EncodingBuffer(unsigned int capacity) : mDefaultEncoder(capacity)
{
    mpEncoder = &mDefaultEncoder;
}
// 0x83305E10
EncodingBuffer::~EncodingBuffer()
{
}
// 0x83305E50
void EncodingBuffer::EncodeBool(bool in)
{

    unsigned char tempValue = in;

    assert((tempValue == 0) || (tempValue == 1));
    EncodeUint8(tempValue);
}
// 0x83305EC8
void EncodingBuffer::EncodeChar(char in)
{
    EncodeSint8(in);
}
// 0x83305EF8
void EncodingBuffer::EncodeUint8(unsigned char in)
{
    GetEncoder()->PutIntegerData(in, 1);
}
// 0x83305F58
void EncodingBuffer::EncodeSint8(signed char in)
{
    // Signed values are sent biased by 2^(n-1) (offset binary): the most negative one is sent as 0
    // and the unsigned order of the encodings is the signed order of the values. The negative and
    // the non-negative half are computed separately (32-bit and 64-bit arithmetic), with the
    // same result.



    if ((unsigned char)in >= 0x80u)
    {
        GetEncoder()->PutIntegerData((unsigned int)(in + 0x80), 1);
    }
    else
    {
        GetEncoder()->PutIntegerData((unsigned __int64)in + 0x80, 1);
    }
}

// 0x83306010
void EncodingBuffer::EncodeUint16(unsigned short in)
{
    GetEncoder()->PutIntegerData(in, 2);
}


// 0x83306070
void EncodingBuffer::EncodeSint16(short in)
{
    // Biased by 2^15 (see EncodeSint8).







    if ((unsigned short)in >= 0x8000u)
    {
        GetEncoder()->PutIntegerData((unsigned int)(in + 0x8000), 2);
    }
    else
    {
        GetEncoder()->PutIntegerData((unsigned __int64)in + 0x8000, 2);
    }
}


// 0x83306138
void EncodingBuffer::EncodeUint32(unsigned int in)
{
    GetEncoder()->PutIntegerData(in, 4);
}


// 0x83306198
void EncodingBuffer::EncodeSint32(int in)
{
    // Biased by 2^31 (see EncodeSint8).







    if (in < 0)
    {
        GetEncoder()->PutIntegerData((unsigned int)in + 0x80000000, 4);
    }
    else
    {
        GetEncoder()->PutIntegerData((unsigned __int64)in + 0x80000000, 4);
    }
}


// 0x83306250
void EncodingBuffer::EncodeSint64(__int64 in)
{
    // Biased by 2^63 (see EncodeSint8).






    if (in < 0)
    {
        GetEncoder()->PutIntegerData((unsigned __int64)in + 0x8000000000000000ui64, 8);
    }
    else
    {
        GetEncoder()->PutIntegerData((unsigned __int64)in + 0x8000000000000000ui64, 8);
    }
}

// 0x83306308
void EncodingBuffer::EncodeUint64(unsigned __int64 in)
{
    GetEncoder()->PutIntegerData(in, 8);
}

// 0x83306368
void EncodingBuffer::EncodeFloat(float in)
{
    unsigned int *data = (unsigned int *)&in;
    EncodeUint32(*data);
}

// 0x833063B0
void EncodingBuffer::EncodeDouble(double in)
{
    unsigned __int64 *data = (unsigned __int64 *)&in;
    EncodeUint64(*data);
}
// 0x833063F8
void EncodingBuffer::EncodeString(const char *data)
{
    if (data == NULL)
    {
        EncodeString(data, 0);
    }
    else
    {
        EncodeString(data, strlen(data));
    }
}
// 0x83306458
void EncodingBuffer::EncodeString(const char *data, int dataLen)
{
    EncodeBinaryExtent(data, dataLen);
}


// 0x83306490
void EncodingBuffer::EncodeBinary(const char *data, unsigned int dataLen)
{
    GetEncoder()->PutBinaryData(data, dataLen);
}




// 0x833064F0
void EncodingBuffer::EncodeBinaryExtent(const char *data, unsigned int dataLen)
{
    unsigned int oldPosition = GetPosition();
    unsigned int oldDataLen = GetDataLen();

    EncodeSint32(dataLen);
    EncodeBinary(data, dataLen);

    if (GetEncoder()->GetErrorCode() != 0)
    {
        // Take the partly written extent back.
        SeekPosition(oldPosition);
        SeekDataLen(oldDataLen);
    }
}

// 0x83306588
void EncodingBuffer::EncodeObject(const Encodable &in)
{
    unsigned int oldPosition = GetPosition();
    unsigned int oldDataLen = GetDataLen();

    GetEncoder()->SetError(in.ToBuffer(*this));
    if (GetErrorCode() != 0)
    {
        // Take the partly written object back.
        SeekPosition(oldPosition);
        SeekDataLen(oldDataLen);
    }
}
// 0x83306638
void EncodingBuffer::ToStream(char *out)
{
    GetEncoder()->ToStream(out);
}
















// 0x83306678
DecodingBuffer::DecodingBuffer(const char *pData, unsigned int dataLen) : mDefaultEncoder(pData, dataLen)
{
    mpEncoder = &mDefaultEncoder;
}

// 0x833066E0
DecodingBuffer::DecodingBuffer(char *pData, unsigned int dataLen, bool copy) : mDefaultEncoder(pData, dataLen, copy)
{
    mpEncoder = &mDefaultEncoder;
}

// 0x83306750
DecodingBuffer::DecodingBuffer(const DefaultEncoder &in, bool copy) : mDefaultEncoder(in.GetData(), in.GetDataLen(), copy)
{
    mpEncoder = &mDefaultEncoder;
}
// 0x833067C8
DecodingBuffer::~DecodingBuffer()
{
}
// 0x83306808
void DecodingBuffer::DecodeBool(bool &out) const
{


    unsigned char tempValue = 0;

    DecodeUint8(tempValue);

    assert((tempValue == 0) || (tempValue == 1));

    out = (tempValue == 1);
}
// 0x833068B0
void DecodingBuffer::DecodeChar(char &out) const
{
    DecodeSint8((signed char &)out);
}
// 0x833068E0
void DecodingBuffer::DecodeUint8(unsigned char &out) const
{
    unsigned __int64 tempValue = 0;

    GetEncoder()->GetIntegerData(tempValue, 1);

    out = (unsigned char)tempValue;
}


// 0x83306968
void DecodingBuffer::DecodeSint8(signed char &out) const
{

    unsigned __int64 tempValue = 0;


    GetEncoder()->GetIntegerData(tempValue, 1);

    // Remove the bias of 2^7 (EncodingBuffer::EncodeSint8); the halves are computed separately, with
    // the same result.





    if (tempValue >= 0x80)
    {
        out = (signed char)(tempValue - 0x80);
    }
    else
    {
        out = (signed char)tempValue - 0x80u;
    }
}

// 0x83306A20
void DecodingBuffer::DecodeUint16(unsigned short &out) const
{
    unsigned __int64 tempValue = 0;

    GetEncoder()->GetIntegerData(tempValue, 2);

    out = (unsigned short)tempValue;
}


// 0x83306AA8
void DecodingBuffer::DecodeSint16(short &out) const
{

    unsigned __int64 tempValue = 0;


    GetEncoder()->GetIntegerData(tempValue, 2);

    // Remove the bias of 2^15 (see DecodeSint8).






    if (tempValue >= 0x8000)
    {
        out = (short)(tempValue - 0x8000);
    }
    else
    {



        out = (short)tempValue - 0x8000u;
    }



}
// 0x83306B70
void DecodingBuffer::DecodeUint32(unsigned int &out) const
{
    unsigned __int64 tempValue = 0;

    GetEncoder()->GetIntegerData(tempValue, 4);

    out = (unsigned int)tempValue;
}

// 0x83306BF8
void DecodingBuffer::DecodeSint32(int &out) const
{


    unsigned __int64 tempValue = 0;

    GetEncoder()->GetIntegerData(tempValue, 4);

    // Remove the bias of 2^31 (see DecodeSint8).






    if (tempValue >= 0x80000000)
    {
        out = (int)(tempValue - 0x80000000);
    }
    else
    {



        out = (int)tempValue - 0x80000000;
    }



}

// 0x83306CC0
void DecodingBuffer::DecodeSint64(__int64 &out) const
{

    unsigned __int64 tempValue = 0;

    GetEncoder()->GetIntegerData(tempValue, 8);

    // Remove the bias of 2^63 (see DecodeSint8).






    if (tempValue >= 0x8000000000000000ui64)
    {
        out = tempValue - 0x8000000000000000ui64;
    }
    else
    {



        out = tempValue - 0x8000000000000000ui64;
    }



}
// 0x83306D80
void DecodingBuffer::DecodeUint64(unsigned __int64 &out) const
{
    GetEncoder()->GetIntegerData(out, 8);
}
// 0x83306DC8
void DecodingBuffer::DecodeFloat(float &out) const
{
    unsigned int *pData = (unsigned int *)&out;
    DecodeUint32(*pData);
}
// 0x83306E10
void DecodingBuffer::DecodeDouble(double &out) const
{
    unsigned __int64 *pData = (unsigned __int64 *)&out;
    DecodeUint64(*pData);
}
// 0x83306E58
void DecodingBuffer::DecodeString(char *pData, int maxBytes) const
{
    int numBytes = 0;
    DecodeSint32(numBytes);

    if (GetEncoder()->ExceedsData(numBytes))
        // Not that many bytes left.
        GetEncoder()->SetError(ENCODABLE_ERR_NO_DATA);
    else
    {
        // The whole string is read; the terminator goes at maxBytes when it is longer.
        DecodeBinary(pData, numBytes);
        pData[(numBytes < maxBytes) ? numBytes : maxBytes] = '\0';
    }
}

// 0x83306F40
void DecodingBuffer::DecodeBinary(char *pData, unsigned int numBytes) const
{
    if (numBytes <= 0)
        return;

    GetEncoder()->GetBinaryData(pData, numBytes);
}
// 0x83306FA8
void DecodingBuffer::DecodeBinaryExtent(char *data, unsigned int &dataLen, unsigned int capacity) const
{
    unsigned int checkpoint = GetPosition();

    int len = 0;
    DecodeSint32(len);

    DefaultEncoder *buf = GetEncoder();
    if (capacity < len)
    {
        buf->SetError(ENCODABLE_ERR_BUFFER_OVERRUN);
    }
    else if (buf->ExceedsData(len))
    {
        buf->SetError(ENCODABLE_ERR_NO_DATA);
    }
    else
    {
        DecodeBinary(data, len);
    }

    if (GetErrorCode() != 0)
    {
        // Back to before the length.
        SeekPosition(checkpoint);
        dataLen = 0;
    }
    else
    {
        dataLen = len;
    }
}


// 0x833070C0
void DecodingBuffer::DecodeObject(Encodable &out) const
{
    unsigned int oldPosition = GetPosition();

    GetEncoder()->SetError(out.FromBuffer(*this));
    if (GetErrorCode() != 0)
    {
        // Back to before the object.
        SeekPosition(oldPosition);
    }

}

} // namespace Fesl
