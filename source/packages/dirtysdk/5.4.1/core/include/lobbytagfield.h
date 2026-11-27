// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock TagField (C linkage): records of name=value fields separated by a divider character (newline by
/// default): find, delete, rename and merge fields, and typed get and set (raw, number, flags, address, token,
/// string, binary, structure, epoch, date and float values).

#ifndef LOBBYTAGFIELD_H
#define LOBBYTAGFIELD_H

#if defined _MSC_VER
    #pragma once
#endif

/// Field types of a TagFieldSetStructure/TagFieldGetStructure pattern (the pattern characters).
typedef enum TagFieldPatternE
{
    TAGFIELD_PATTERN_INT8 = 'b',
    TAGFIELD_PATTERN_INT16 = 'w',
    TAGFIELD_PATTERN_INT32 = 'l',
    TAGFIELD_PATTERN_STR = 's'
} TagFieldPatternE;

/// Type and offset of one structure field, filled in by TagFieldGetStructureOffsets.
typedef struct TagFieldStructPtrT
{
    TagFieldPatternE eType;
    int iOffset;
} TagFieldStructPtrT;

#ifdef __cplusplus
extern "C" {
#endif

char TagFieldDivider(char iDivider);

void TagFieldFormat(char *record, unsigned char marker);

int TagFieldDelete(char *record, const char *name);

int TagFieldRename(char *record, int reclen, char *oldname, char *newname);

int TagFieldDupl(char *pRecord, int iReclen, const char *pData);

int TagFieldMerge(char *pRecord_, int iReclen, const char *pMerge_);

const char *TagFieldFind(const char *pRecord_, const char *pName_);

const char *TagFieldFind2(const char *pRecord, const char *pName1, const char *pName2);

const char *TagFieldFindIdx(const char *pRecord, const char *pName, int iIdx);

int TagFieldSetRaw(char *pRecord_, int iReclen, const char *pName, const char *pData_);

int TagFieldGetRaw(const char *pData, char *pBuffer, int iBuflen, const char *pDefval);

int TagFieldSetNumber(char *pRecord, int iReclen, const char *pName, int iValue);

int TagFieldSetNumber64(char *pRecord, int iReclen, const char *pName, __int64 iValue);

int TagFieldGetNumber(const char *pData, int iDefval);

__int64 TagFieldGetNumber64(const char *pData, __int64);

int TagFieldSetFlags(char *pRecord, int iReclen, const char *pName, int iValue);

int TagFieldGetFlags(const char *pData, int iDefault);

int TagFieldSetAddress(char *pRecord, int iReclen, const char *pName, unsigned int uAddr);

unsigned int TagFieldGetAddress(const char *pData, unsigned int iDefval);

int TagFieldSetToken(char *pRecord, int iReclen, const char *pName, int iToken);

int TagFieldGetToken(const char *pData_, int iDefault);

int TagFieldSetString(char *pRecord_, int iReclen, const char *pName, const char *pValue_);

int TagFieldGetString(const char *data, char *buffer, int buflen, const char *defval);

int TagFieldSetBinary(char *pRecord, int iReclen, const char *pName, const void *pValue_, int iVallen);

int TagFieldSetBinary7(char *pRecord, int iReclen, const char *pName, const void *pValue_, int iVallen);

int TagFieldGetBinary(const char *pData_, void *pBuffer_, int iBuflen);

int TagFieldSetStructure(char *pRecord, int iReclen, const char *pName, const void *pStruct_, int iLength, const char *pPattern);

int TagFieldGetStructure(const char *pData, void *pBuf, int iLen, const char *pPat);

int TagFieldSetEpoch(char *pRecord, int iReclen, const char *pName, unsigned int uEpoch);

unsigned int TagFieldGetEpoch(const char *pData, unsigned int uDefval);

int TagFieldSetDate(char *record, int reclen, const char *name, int year, int month, int day, int hour, int minute, int second, int gmt);

int TagFieldGetDate(const char *data, int *pyear, int *pmonth, int *pday, int *phour, int *pminute, int *psecond, int gmt);

int TagFieldSetFloat(char *pRecord, int iReclen, const char *pName, float fValue);

float TagFieldGetFloat(const char *pData, float fDefval);

int TagFieldPrintf(char *pRecord, int iLength, const char *pFormat, ...);

int TagFieldGetDelim(const char *data, char *buffer, int buflen, const char *defval, int index, int delim);

int TagFieldFirst(const char *record, char *nameptr, int namelen);

const char *TagFieldFindNext(const char *pRecord, char *pName, int iNameSize);

int TagFieldGetStructureOffsets(const char *pPat, TagFieldStructPtrT *pPtrs, int iNumPtrs);

#ifdef __cplusplus
}
#endif

#endif // LOBBYTAGFIELD_H
