// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl game manager packet encoding: DefaultEncoder (the byte buffer) and the typed writer and reader
/// over it, EncodingBuffer and DecodingBuffer.
/// The one-line inline members sit on the lines the binary's line records give them (DefaultEncoder
/// 250-385, EncodingBuffer 695-765, DecodingBuffer 1040-1103), hence the blank stretches.

#ifndef FESL_GAMEMANAGER_ENCODABLE_H
#define FESL_GAMEMANAGER_ENCODABLE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class DecodingBuffer;
class Encodable;
class EncodingBuffer;

/// The byte buffer of a game manager packet: wraps or owns a data block (a built-in one of
/// DEFAULT_BUFFER_SIZE bytes, or one allocated or given), with the length of the data in it, a read and
/// write position, integers packed in a given number of bytes, and the error code of the first failed
/// operation. The position and error code also change in const reads (mutable).
class DefaultEncoder
{
protected:
    static const unsigned int DEFAULT_BUFFER_SIZE = 1024;
    char *mpData;
    char mDefaultData[1024];
    unsigned int mDataLen;
    unsigned int mCapacity;
    mutable unsigned int mPosition;
    mutable int mErrorCode;
    bool mOwnsMemory;

public:

























































































































































































    DefaultEncoder(DefaultEncoder *encodable, bool copy);

    DefaultEncoder(char *data, unsigned int dataLen, bool copy);

    DefaultEncoder(const char *data, unsigned int dataLen);

    DefaultEncoder(unsigned int capacity);

    virtual ~DefaultEncoder();

    virtual int ToBuffer(EncodingBuffer &buf) const;

    int FromBuffer(const DecodingBuffer &buf);

    void Reinitialize(char *data, unsigned int dataLen, bool copy);

    void Reinitialize(unsigned int capacity);

    void Resize(unsigned int capacity);

    void Reset();

    void SeekPosition(unsigned int position);

    void SeekDataLen(unsigned int dataLen);

    char *GetData() const { return mpData; }  // 0x83331948









    unsigned int GetDataLen() const { return mDataLen; }  // 0x83331978









    unsigned int GetPosition() const { return mPosition; }  // 0x83331A38
























    unsigned int GetCapacity() const;

    bool OwnsMemory() const;

    void SetError(int code) const { mErrorCode = code; }  // 0x833319A8









    int GetErrorCode() const { return mErrorCode; }  // 0x83256FD8























































    virtual void PutIntegerData(unsigned __int64 in, unsigned int numBytes);

    virtual void PutBinaryData(const char *data, unsigned int dataLen);

    void GetIntegerData(unsigned __int64 &out, unsigned int numBytes);

    void GetBinaryData(char *data, unsigned int numBytes) const;

    bool ExceedsCapacity(unsigned int numBytes) const { return (mPosition + numBytes) > mCapacity; }  // 0x83331B10











    bool ExceedsData(unsigned int numBytes) const { return (GetPosition() + numBytes) > GetDataLen(); }  // 0x833319D8






















































































































































































































































    void ToStream(char *out);

protected:
    void Initialize(char *data, unsigned int dataLen, bool copy);

    void Initialize(unsigned int capacity);

    void InternalEncode(unsigned __int64 in, unsigned int numBytes, char *data, unsigned int &position);

    void InternalDecode(unsigned __int64 &out, unsigned int numBytes, char *data, unsigned int &position);
};

/// Writes typed values (integers, floats, strings, binary data, Encodable objects) into a DefaultEncoder:
/// its own one of the given capacity, or one a derived class gives.
class EncodingBuffer
{
    DefaultEncoder *mpEncoder;
    DefaultEncoder mDefaultEncoder;

protected:
    EncodingBuffer(DefaultEncoder *buf);

public:
    EncodingBuffer(unsigned int capacity);

    virtual ~EncodingBuffer();

    void EncodeBool(bool in);

    void EncodeChar(char in);

    void EncodeSint8(signed char in);

    void EncodeUint8(unsigned char in);

    void EncodeSint16(short in);

    void EncodeUint16(unsigned short in);

    void EncodeSint32(int in);

    void EncodeUint32(unsigned int in);

    void EncodeSint64(__int64 in);

    void EncodeUint64(unsigned __int64 in);

    void EncodeFloat(float in);

    void EncodeDouble(double in);

    void EncodeString(const char *data, int dataLen);

    void EncodeString(const char *data);

    void EncodeBinary(const char *data, unsigned int dataLen);

    void EncodeBinaryExtent(const char *data, unsigned int dataLen);

    void EncodeObject(const Encodable &in);

    void ToStream(char *out);

    void SeekPosition(unsigned int pos) const { mpEncoder->SeekPosition(pos); }  // 0x83331BE8










    void SeekDataLen(unsigned int dataLen) const { mpEncoder->SeekDataLen(dataLen); }  // 0x83331C20








    unsigned int GetDataLen() const { return mpEncoder->GetDataLen(); }  // 0x83331C58
















    unsigned int GetCapacity() const;

    unsigned int GetPosition() const { return mpEncoder->GetPosition(); }  // 0x83331C90










    int GetErrorCode() const { return mpEncoder->GetErrorCode(); }  // 0x83256FA0









    const char *GetData() const { return mpEncoder->GetData(); }  // 0x83333D28









    DefaultEncoder *GetEncoder() const { return mpEncoder; }  // 0x83331BB8
































































































































































































































};

/// Reads typed values (integers, floats, strings, binary data, Encodable objects) from a DefaultEncoder:
/// its own copy or wrapper of the data, or one given.
class DecodingBuffer
{
    DefaultEncoder *mpEncoder;
    DefaultEncoder mDefaultEncoder;

public:
    DecodingBuffer(const DefaultEncoder &in, bool copy);

    DecodingBuffer(char *pData, unsigned int dataLen, bool copy);

    DecodingBuffer(const char *pData, unsigned int dataLen);

    virtual ~DecodingBuffer();

    void DecodeBool(bool &out) const;

    void DecodeChar(char &out) const;

    void DecodeSint8(signed char &out) const;

    void DecodeUint8(unsigned char &out) const;

    void DecodeSint16(short &out) const;

    void DecodeUint16(unsigned short &out) const;

    void DecodeSint32(int &out) const;

    void DecodeUint32(unsigned int &out) const;

    void DecodeSint64(__int64 &out) const;

    void DecodeUint64(unsigned __int64 &out) const;

    void DecodeFloat(float &out) const;

    void DecodeDouble(double &out) const;

    void DecodeString(char *pData, int maxBytes) const;

    void DecodeBinary(char *pData, unsigned int numBytes) const;

    void DecodeBinaryExtent(char *data, unsigned int &dataLen, unsigned int capacity) const;

    void DecodeObject(Encodable &out) const;

    int GetErrorCode() const { return mpEncoder->GetErrorCode(); }  // 0x83257008












    void SeekPosition(unsigned int position) const { mpEncoder->SeekPosition(position); }  // 0x83331A68

























    unsigned int GetDataLen() const;

    unsigned int GetCapacity() const;

    unsigned int GetPosition() const { return mpEncoder->GetPosition(); }  // 0x83331AA0









    const char *GetData() const { return mpEncoder->GetData(); }  // 0x83331AD8









    DefaultEncoder *GetEncoder() const { return mpEncoder; }  // 0x83331D18
};

} // namespace Fesl

#endif // FESL_GAMEMANAGER_ENCODABLE_H
