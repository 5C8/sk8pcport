// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoSSL: SSL 3.0 client over a DirtySock TCP socket (or a plain TCP connection when not
/// secure): RSA key exchange with RC4-128 and MD5 or SHA1 MACs, the server's X.509 certificate checked
/// against the built-in certificate authorities, and record framing for the application data.

#include "cryptarc4.h"
#include "cryptmd5.h"
#include "cryptrsa.h"
#include "cryptsha1.h"
#include "dirtydefs.h"
#include "dirtylib.h"
#include "dirtymem.h"
#include "dirtynet.h"
#include "protossl.h"
#include "platform/platform.h"

#include <stdlib.h>
#include <string.h>
#include <winsockx.h>

/*** Defines **********************************************************************************/

#define DEBUG_ENC_PERF          (0)             //!< show the connection time when a connection closes

#define PROTOSSL_MEMID          ('pssl')        //!< memory id of the module state and the secure state

#define SSL_MIN_PACKET          (5)             //!< smallest packet (5 bytes framing)
#define SSL_SNDMAX_PACKET       (16384)         //!< max send packet buffer
#define SSL_RCVMAX_PACKET       (16384)         //!< max recv packet buffer
#define SSL_SNDOVH_PACKET       (384)           //!< reserve space for header/mac in send packet
#define SSL_SNDLIM_PACKET       (SSL_SNDMAX_PACKET-SSL_SNDOVH_PACKET)  //!< max send user payload size

#define SSL3_VERSION_MAJOR      (3)             //!< SSL 3.0 protocol version
#define SSL3_VERSION_MINOR      (0)

// SSL3 record types
#define SSL3_REC_CIPHER         (20)            //!< cipher change record
#define SSL3_REC_ALERT          (21)            //!< alert record
#define SSL3_REC_HANDSHAKE      (22)            //!< handshake record
#define SSL3_REC_APPLICATION    (23)            //!< application data record

// SSL3 handshake message types
#define SSL3_MSG_HEADER_SIZE    (4)             //!< handshake header: type and 24-bit length
#define SSL3_MSG_CLIENT_HELLO   (1)             //!< client hello
#define SSL3_MSG_SERVER_HELLO   (2)             //!< server hello
#define SSL3_MSG_CERTIFICATE    (11)            //!< certificate
#define SSL3_MSG_SERVER_KEY     (12)            //!< server key data
#define SSL3_MSG_CERT_REQ       (13)            //!< certificate request
#define SSL3_MSG_SERVER_DONE    (14)            //!< server handshake done
#define SSL3_MSG_CLIENT_KEY     (16)            //!< client key data
#define SSL3_MSG_FINISHED       (20)            //!< handshake finished

// cipher suite parameters
#define SSL3_KEY_RSA            (1)             //!< use rsa key exchange
#define SSL3_ENC_RC4            (1)             //!< use rc4 encryption
#define SSL3_KEYLEN_128         (16)            //!< 128-bit key length in bytes
#define SSL3_MAC_MD5            (16)            //!< md5 mac (and digest) size
#define SSL3_MAC_SHA            (20)            //!< sha1 mac (and digest) size
#define SSL3_PAD_MD5            (48)            //!< size of the md5 mac pads
#define SSL3_PAD_SHA            (40)            //!< size of the sha1 mac pads

// SSL3 alerts
#define SSL3_ALERT_LEVEL_WARNING     (1)
#define SSL3_ALERT_DESC_CLOSE_NOTIFY (0)

// ASN.1 tags
#define ASN_PRIMITIVE           (0x00)
#define ASN_CONSTRUCT           (0x20)
#define ASN_TYPE_INTEGER        (0x02)
#define ASN_TYPE_BITSTRING      (0x03)
#define ASN_TYPE_OBJECT         (0x06)
#define ASN_TYPE_SEQN           (0x10)
#define ASN_TYPE_SET            (0x11)
#define ASN_TYPE_PRINTSTR       (0x13)
#define ASN_TYPE_T61            (0x14)
#define ASN_TYPE_UTCTIME        (0x17)

/*** Macros ***********************************************************************************/

// This module's sockaddr port and address stores compile like commudp.c's, not like the dirtynet.h
// forms: the port bytes are stored zero-extended, through an unsigned char view of sa_data, and the
// address bytes as char values. The other sockaddr accessors are the dirtynet.h ones.
#undef SockaddrInSetPort
#define SockaddrInSetPort(addr,val) { ((unsigned char *)(addr)->sa_data)[0] = (unsigned char)((val)>>8); ((unsigned char *)(addr)->sa_data)[1] = (unsigned char)(val); }
#undef SockaddrInSetAddr
#define SockaddrInSetAddr(addr,val) { unsigned int val2 = (val); (addr)->sa_data[5] = (char)val2; val2 >>= 8; (addr)->sa_data[4] = (char)val2; val2 >>= 8; (addr)->sa_data[3] = (char)val2; val2 >>= 8; (addr)->sa_data[2] = (char)val2; }

/*** Type Definitions *************************************************************************/

/// Protocol states (ProtoSSLRefT iState).
enum
{
    ST_IDLE = 0,
    ST_ADDR,                        //!< resolving the host name
    ST_CONN,                        //!< connect to be started
    ST_WAIT_CONN,                   //!< waiting for the connect to complete
    ST3_SEND_HELLO = 20,            //!< SSL3 handshake states
    ST3_RECV_HELLO,
    ST3_SEND_KEY,
    ST3_SEND_CHANGE,
    ST3_SEND_FINISH,
    ST3_RECV_CHANGE,
    ST3_RECV_FINISH,
    ST3_SECURE = 30,                //!< secure connection established
    ST_UNSECURE,                    //!< plain TCP connection established
    ST_FAIL = 0x1000,               //!< failure states
    ST_FAIL_DNS,
    ST_FAIL_CONN,
    ST_FAIL_CERT,
    ST_FAIL_SECURE
};

/// ASN.1 object types recognized in certificates (_SSL_ObjectList).
enum
{
    ASN_OBJ_NONE = 0,
    ASN_OBJ_COUNTRY,
    ASN_OBJ_STATE,
    ASN_OBJ_CITY,
    ASN_OBJ_ORGANIZATION,
    ASN_OBJ_UNIT,
    ASN_OBJ_COMMON,
    ASN_OBJ_RSA_PKCS_KEY,
    ASN_OBJ_RSA_PKCS_MD5,
    ASN_OBJ_RSA_PKCS_SHA1
};

/// Cipher suite parameters (5 bytes): the two-byte suite identifier and the key exchange, encryption
/// and MAC algorithms.
typedef struct CipherSuiteT
{
    unsigned char uIdent[2];        //!< two-byte identifier
    unsigned char uKey;             //!< key exchange algorithm (SSL3_KEY_*)
    unsigned char uEnc;             //!< encryption algorithm (SSL3_ENC_*)
    unsigned char uMac;             //!< MAC digest size (SSL3_MAC_*)
} CipherSuiteT;

/// Built-in certificate authority (36 bytes): the issuer names a server certificate must carry and
/// the public key its signature is checked with.
typedef struct ProtoSSLCACertT
{
    struct
    {
        const char *pCountry;
        const char *pState;
        const char *pCity;
        const char *pOrg;
        const char *pUnit;
        const char *pCommon;
    } Issuer;                       //!< identity of this certificate authority
    const unsigned char *pModulus;  //!< public key modulus for signature verification
    unsigned int uModulusSize;      //!< size of public key modulus
    const unsigned char strExponent[4]; //!< public key exponent
} ProtoSSLCACertT;

/// Parsed X.509 certificate (1224 bytes): issuer and subject names, validity, serial number,
/// signature and public key.
typedef struct X509CertificateT
{
    int version;
    struct
    {
        char strCountry[32];
        char strState[32];
        char strCity[32];
        char strOrg[32];
        char strUnit[32];
        char strCommon[32];
    } Issuer;                       //!< certificate was issued by (matches a certificate authority)
    struct
    {
        char strCountry[32];
        char strState[32];
        char strCity[32];
        char strOrg[32];
        char strUnit[32];
        char strCommon[32];
    } Subject;                      //!< certificate was issued for this site
    char strGoodFrom[32];           //!< good from this date
    char strGoodTill[32];           //!< until this date
    int iSerialSize;                //!< certificate serial number
    unsigned char SerialData[32];   //!< certificate serial data
    int iSigType;                   //!< digital signature type
    int iSigSize;                   //!< size of signature data
    unsigned char SigData[128];     //!< digital signature data
    int iKeyType;                   //!< public key algorithm type
    unsigned char KeyParm[64];
    int iKeySize;                   //!< size of the public key data
    unsigned char KeyData[256];     //!< public key data (the RSA modulus and exponent)
    int iKeyModSize;                //!< size of public key modulus
    unsigned char KeyModData[129];  //!< public key modulus
    int iKeyExpSize;                //!< size of public key exponent
    unsigned char KeyExpData[129];  //!< public key exponent
} X509CertificateT;

/// Secure connection state (35032 bytes): record sequence numbers and buffer progress, the selected
/// cipher suite, handshake randoms and key material, the running handshake hashes, the RC4 states,
/// the server certificate and the send and receive record buffers.
typedef struct SecureStateT
{
    unsigned int uTimer;            //!< base of setup timing
    unsigned int uSendSeqn;         //!< send sequence number
    int iSendProg;                  //!< progress within send
    int iSendSize;                  //!< total bytes to send
    unsigned int uRecvSeqn;         //!< recv sequence number
    int iRecvProg;                  //!< progress receiving packet data
    int iRecvSize;                  //!< total bytes to receive (record size)
    int iRecvBase;                  //!< progress processing packet data
    const CipherSuiteT *pCipher;    //!< selected cipher suite
    unsigned char ClientRandom[32]; //!< clients random seed
    unsigned char ServerRandom[32]; //!< servers random seed
    unsigned char PreMasterKey[48]; //!< pre-master-key
    unsigned char MasterKey[48];    //!< master key
    unsigned char KeyBlock[128];    //!< key block
    unsigned char *pServerMAC;      //!< server mac secret
    unsigned char *pClientMAC;      //!< client mac secret
    unsigned char *pServerKey;      //!< server key secret
    unsigned char *pClientKey;      //!< client key secret
    CryptMD5T HandshakeMD5;         //!< MD5 of all handshake data
    CryptSha1T HandshakeSHA;        //!< SHA of all handshake data
    CryptArc4T ReadArc4;            //!< decryption state (also the random generator state)
    CryptArc4T WriteArc4;           //!< encryption state
    X509CertificateT Cert;          //!< the x509 certificate
    unsigned char SendData[SSL_SNDMAX_PACKET];  //!< send record buffer
    unsigned char RecvData[SSL_RCVMAX_PACKET];  //!< receive record buffer
} SecureStateT;

/// ProtoSSL module state (296 bytes; protossl.h declares it opaque): socket, host lookup, peer
/// address, protocol state and the secure state of a secure connection.
struct ProtoSSLRefT
{
    SocketT *pSock;                 //!< comm socket
    HostentT *pHost;                //!< host entry
    int iMemGroup;                  //!< module mem group id
    char strHost[256];              //!< host that we connect to
    struct sockaddr PeerAddr;       //!< peer info
    int iState;                     //!< protocol state
    int iClosed;                    //!< socket closed flag
    SecureStateT *pSecure;          //!< secure state reference
};

/*** Variables ********************************************************************************/

//! SSL3 MAC pad1 (0x36 bytes; md5 uses 48, sha1 40)
static const unsigned char _SSL3_Pad1[48] =
{
    0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36,
    0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36,
    0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36
};

//! SSL3 MAC pad2 (0x5c bytes; md5 uses 48, sha1 40)
static const unsigned char _SSL3_Pad2[48] =
{
    0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c,
    0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c,
    0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c, 0x5c
};

//! supported cipher suites, in order of preference
static const CipherSuiteT _SSL3_CipherSuite[2] =
{
    { { 0, 5 }, SSL3_KEY_RSA, SSL3_ENC_RC4, SSL3_MAC_SHA },    // SSL_RSA_WITH_RC4_128_SHA
    { { 0, 4 }, SSL3_KEY_RSA, SSL3_ENC_RC4, SSL3_MAC_MD5 }     // SSL_RSA_WITH_RC4_128_MD5
};

//! ASN.1 object identifiers of the certificate fields this module reads
static const struct
{
    int iType;
    int iSize;
    unsigned char strData[16];
} _SSL_ObjectList[10] =
{
    { ASN_OBJ_COUNTRY, 3, { 0x55, 0x04, 0x06 } },
    { ASN_OBJ_CITY, 3, { 0x55, 0x04, 0x07 } },
    { ASN_OBJ_STATE, 3, { 0x55, 0x04, 0x08 } },
    { ASN_OBJ_ORGANIZATION, 3, { 0x55, 0x04, 0x0a } },
    { ASN_OBJ_UNIT, 3, { 0x55, 0x04, 0x0b } },
    { ASN_OBJ_COMMON, 3, { 0x55, 0x04, 0x03 } },
    { ASN_OBJ_RSA_PKCS_KEY, 9, { 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01 } },
    { ASN_OBJ_RSA_PKCS_MD5, 9, { 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x04 } },
    { ASN_OBJ_RSA_PKCS_SHA1, 9, { 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x05 } },
    { ASN_OBJ_NONE, 0, { 0 } }
};

//! EA OTG3 certificate authority public key modulus
static const unsigned char _ProtoSSL_LobbyServerModulus3[128] =
{
    0x92, 0x75, 0xa1, 0x5b, 0x08, 0x02, 0x40, 0xb8, 0x9b, 0x40, 0x2f, 0xd5, 0x9c, 0x71, 0xc4, 0x51,
    0x58, 0x71, 0xd8, 0xf0, 0x2d, 0x93, 0x7f, 0xd3, 0x0c, 0x8b, 0x1c, 0x7d, 0xf9, 0x2a, 0x04, 0x86,
    0xf1, 0x90, 0xd1, 0x31, 0x0a, 0xcb, 0xd8, 0xd4, 0x14, 0x12, 0x90, 0x3b, 0x35, 0x6a, 0x06, 0x51,
    0x49, 0x4c, 0xc5, 0x75, 0xee, 0x0a, 0x46, 0x29, 0x80, 0xf0, 0xd5, 0x3a, 0x51, 0xba, 0x5d, 0x6a,
    0x19, 0x37, 0x33, 0x43, 0x68, 0x25, 0x2d, 0xfe, 0xdf, 0x95, 0x26, 0x36, 0x7c, 0x43, 0x64, 0xf1,
    0x56, 0x17, 0x0e, 0xf1, 0x67, 0xd5, 0x69, 0x54, 0x20, 0xfb, 0x3a, 0x55, 0x93, 0x5d, 0xd4, 0x97,
    0xbc, 0x3a, 0xd5, 0x8f, 0xd2, 0x44, 0xc5, 0x9a, 0xff, 0xcd, 0x0c, 0x31, 0xdb, 0x9d, 0x94, 0x7c,
    0xa6, 0x66, 0x66, 0xfb, 0x4b, 0xa7, 0x5e, 0xf8, 0x64, 0x4e, 0x28, 0xb1, 0xa6, 0xb8, 0x73, 0x95
};

//! RSA Data Security secure server certificate authority public key modulus
static const unsigned char _ProtoSSL_RSAServerModulus[125] =
{
    0x92, 0xce, 0x7a, 0xc1, 0xae, 0x83, 0x3e, 0x5a, 0xaa, 0x89, 0x83, 0x57, 0xac, 0x25, 0x01, 0x76,
    0x0c, 0xad, 0xae, 0x8e, 0x2c, 0x37, 0xce, 0xeb, 0x35, 0x78, 0x64, 0x54, 0x03, 0xe5, 0x84, 0x40,
    0x51, 0xc9, 0xbf, 0x8f, 0x08, 0xe2, 0x8a, 0x82, 0x08, 0xd2, 0x16, 0x86, 0x37, 0x55, 0xe9, 0xb1,
    0x21, 0x02, 0xad, 0x76, 0x68, 0x81, 0x9a, 0x05, 0xa2, 0x4b, 0xc9, 0x4b, 0x25, 0x66, 0x22, 0x56,
    0x6c, 0x88, 0x07, 0x8f, 0xf7, 0x81, 0x59, 0x6d, 0x84, 0x07, 0x65, 0x70, 0x13, 0x71, 0x76, 0x3e,
    0x9b, 0x77, 0x4c, 0xe3, 0x50, 0x89, 0x56, 0x98, 0x48, 0xb9, 0x1d, 0xa7, 0x29, 0x1a, 0x13, 0x2e,
    0x4a, 0x11, 0x59, 0x9c, 0x1e, 0x15, 0xd5, 0x49, 0x54, 0x2c, 0x73, 0x3a, 0x69, 0x82, 0xb1, 0x97,
    0x39, 0x9c, 0x6d, 0x70, 0x67, 0x48, 0xe5, 0xdd, 0x2d, 0xd6, 0xc8, 0x1e, 0x7b
};

//! Equifax secure certificate authority public key modulus
static const unsigned char _ProtoSSL_EquifaxServerModulus[128] =
{
    0xc1, 0x5d, 0xb1, 0x58, 0x67, 0x08, 0x62, 0xee, 0xa0, 0x9a, 0x2d, 0x1f, 0x08, 0x6d, 0x91, 0x14,
    0x68, 0x98, 0x0a, 0x1e, 0xfe, 0xda, 0x04, 0x6f, 0x13, 0x84, 0x62, 0x21, 0xc3, 0xd1, 0x7c, 0xce,
    0x9f, 0x05, 0xe0, 0xb8, 0x01, 0xf0, 0x4e, 0x34, 0xec, 0xe2, 0x8a, 0x95, 0x04, 0x64, 0xac, 0xf1,
    0x6b, 0x53, 0x5f, 0x05, 0xb3, 0xcb, 0x67, 0x80, 0xbf, 0x42, 0x02, 0x8e, 0xfe, 0xdd, 0x01, 0x09,
    0xec, 0xe1, 0x00, 0x14, 0x4f, 0xfc, 0xfb, 0xf0, 0x0c, 0xdd, 0x43, 0xba, 0x5b, 0x2b, 0xe1, 0x1f,
    0x80, 0x70, 0x99, 0x15, 0x57, 0x93, 0x16, 0xf1, 0x0f, 0x97, 0x6a, 0xb7, 0xc2, 0x68, 0x23, 0x1c,
    0xcc, 0x4d, 0x59, 0x30, 0xac, 0x51, 0x1e, 0x3b, 0xaf, 0x2b, 0xd6, 0xee, 0x63, 0x45, 0x7b, 0xc5,
    0xd9, 0x5f, 0x50, 0xd2, 0xe3, 0x50, 0x0f, 0x3a, 0x88, 0xe7, 0xbf, 0x14, 0xfd, 0xe0, 0xc7, 0xb9
};

//! built-in certificate authorities (the list ends with a NULL country)
static const ProtoSSLCACertT _ProtoSSL_CACerts[4] =
{
    { { "US", "California", "Redwood City", "Electronic Arts, Inc.", "Online Technology Group", "OTG3 Certificate Authority" },
      _ProtoSSL_LobbyServerModulus3, sizeof(_ProtoSSL_LobbyServerModulus3), { 0x00, 0x00, 0x00, 0x03 } },
    { { "US", "", "", "RSA Data Security, Inc.", "Secure Server Certification Authority", "" },
      _ProtoSSL_RSAServerModulus, sizeof(_ProtoSSL_RSAServerModulus), { 0x00, 0x01, 0x00, 0x01 } },
    { { "US", "", "", "Equifax", "Equifax Secure Certificate Auth", "" },
      _ProtoSSL_EquifaxServerModulus, sizeof(_ProtoSSL_EquifaxServerModulus), { 0x00, 0x01, 0x00, 0x01 } },
    { { NULL, NULL, NULL, NULL, NULL, NULL }, NULL, 0, { 0 } }
};

//! random number state: start tick, tick sum, call count and stack garbage sum
unsigned int _ProtoSSL_Random[4];

/*** Private Functions ************************************************************************/

/**
  \brief Generate random data: stir the tick, a call counter and stack garbage into the random
         state, then key RC4 with the state and run it over the buffer.
  \param pRandomBuf  Buffer to fill (NULL only stirs the random state).
  \param iRandomLen  Size of pRandomBuf.
  \param pArc4       RC4 state to use.
*/
// 0x83210638
static void _GenerateRandom(unsigned char *pRandomBuf, int iRandomLen, CryptArc4T *pArc4)
{
    int iCount;

    // init the random state on the first call
    if (_ProtoSSL_Random[0] == 0)
    {
        _ProtoSSL_Random[0] = NetTick();
    }

    // add the current time, the call count and whatever is on the stack
    _ProtoSSL_Random[1] += NetTick();
    _ProtoSSL_Random[2] += 1;
    for (iCount = 0; iCount < 32; iCount++)
    {
        _ProtoSSL_Random[3] += ((unsigned int *)&iCount)[iCount];
    }

    // generate the random data
    if (pRandomBuf != NULL)
    {
        CryptArc4Init(pArc4, (unsigned char *)_ProtoSSL_Random, sizeof(_ProtoSSL_Random), 3);
        CryptArc4Apply(pArc4, pRandomBuf, iRandomLen);
    }
}

/**
  \brief Reset the connection to the unconnected state (closes the socket) and set up or free the
         secure state.
  \param pState   Module state.
  \param iSecure  Nonzero to keep (or allocate) a cleared secure state, zero to free it.
  \return         SOCKERR_NONE, or SOCKERR_NOMEM if the secure state could not be allocated.
*/
// 0x83210418
static int _ResetState(ProtoSSLRefT *pState, int iSecure)
{
    SecureStateT *pSecure;

    // close socket if needed
    if (pState->pSock != NULL)
    {
        SocketClose(pState->pSock);
        pState->pSock = NULL;
    }

    // done with resolver record
    if (pState->pHost != NULL)
    {
        pState->pHost->Free(pState->pHost);
        pState->pHost = NULL;
    }

    // reset the state
    pState->iState = ST_IDLE;
    pState->iClosed = 1;

    // see if we need to get rid of secure state
    if ((iSecure == 0) && (pState->pSecure != NULL))
    {
        DirtyMemFree(pState->pSecure, PROTOSSL_MEMID, pState->iMemGroup);
        pState->pSecure = NULL;
    }

    // see if we need to alloc secure state
    if ((iSecure != 0) && (pState->pSecure == NULL))
    {
        pState->pSecure = (SecureStateT *)DirtyMemAlloc(sizeof(*pState->pSecure), PROTOSSL_MEMID, pState->iMemGroup);
        if (pState->pSecure != NULL)
        {
            memset(pState->pSecure, 0, sizeof(*pState->pSecure));
        }
    }

    // reset secure state if present
    pSecure = pState->pSecure;
    if (pSecure != NULL)
    {
        // stir the random state
        _GenerateRandom(NULL, 0, &pState->pSecure->ReadArc4);

        // reset the send and receive progress
        pSecure->iSendProg = 0;
        pSecure->iSendSize = 0;
        pSecure->uSendSeqn = 0;
        pSecure->iRecvProg = 0;
        pSecure->iRecvSize = 0;
        pSecure->uRecvSeqn = 0;

        // reset the handshake hashes
        CryptMD5Init(&pSecure->HandshakeMD5);
        CryptSha1Init(&pSecure->HandshakeSHA);
    }

    // return allocate error if secure wanted and failed
    return(((iSecure != 0) && (pSecure == NULL)) ? SOCKERR_NOMEM : SOCKERR_NONE);
}

/**
  \brief Build an SSL3 record in the send buffer: header, the two data parts, and (once the cipher
         is active) the MAC and the encryption.
  \param pState    Module state.
  \param uType     Record type (SSL3_REC_*).
  \param pHeadPtr  First data part.
  \param iHeadLen  Size of the first part.
  \param pBodyPtr  Second data part.
  \param iBodyLen  Size of the second part.
  \return          Zero.
*/
// 0x83211EE8
static int _SendPacket(ProtoSSLRefT *pState, unsigned char uType, const void *pHeadPtr, int iHeadLen, const void *pBodyPtr, int iBodyLen)
{
    SecureStateT *pSecure = pState->pSecure;
    unsigned char *pSend;
    int iSize;

    // setup record frame
    pSecure->SendData[0] = uType;
    pSecure->SendData[1] = SSL3_VERSION_MAJOR;
    pSecure->SendData[2] = SSL3_VERSION_MINOR;

    // add the head and body data
    pSend = pSecure->SendData+SSL_MIN_PACKET;
    iSize = 0;
    memcpy(pSend+iSize, pHeadPtr, iHeadLen);
    iSize += iHeadLen;
    memcpy(pSend+iSize, pBodyPtr, iBodyLen);
    iSize += iBodyLen;

    // hash all handshake data for the finish messages
    if (uType == SSL3_REC_HANDSHAKE)
    {
        CryptMD5Update(&pSecure->HandshakeMD5, pSend, iSize);
        CryptSha1Update(&pSecure->HandshakeSHA, pSend, iSize);
    }

    // mac and encrypt once the cipher change has been sent
    if ((pState->iState >= ST3_SEND_FINISH) && (pState->iState <= ST3_SECURE) && (pSecure->pCipher != NULL))
    {
        unsigned char MacTemp[20];
        struct
        {
            unsigned char uSeqn[8];
            unsigned char uType;
            unsigned char uLength[2];
        } MacData;

        // the mac covers the sequence number, the record type and the data length
        MacData.uSeqn[0] = 0;
        MacData.uSeqn[1] = 0;
        MacData.uSeqn[2] = 0;
        MacData.uSeqn[3] = 0;
        MacData.uSeqn[4] = (unsigned char)((pSecure->uSendSeqn>>24)&0xff);
        MacData.uSeqn[5] = (unsigned char)((pSecure->uSendSeqn>>16)&0xff);
        MacData.uSeqn[6] = (unsigned char)((pSecure->uSendSeqn>>8)&0xff);
        MacData.uSeqn[7] = (unsigned char)((pSecure->uSendSeqn>>0)&0xff);
        MacData.uType = pSecure->SendData[0];
        MacData.uLength[0] = (unsigned char)(iSize>>8);
        MacData.uLength[1] = (unsigned char)(iSize>>0);

        // append the md5 mac: md5(secret + pad2 + md5(secret + pad1 + macdata + data))
        if (pSecure->pCipher->uMac == SSL3_MAC_MD5)
        {
            CryptMD5T MD5Context;

            CryptMD5Init(&MD5Context);
            CryptMD5Update(&MD5Context, pSecure->pClientMAC, SSL3_MAC_MD5);
            CryptMD5Update(&MD5Context, _SSL3_Pad1, SSL3_PAD_MD5);
            CryptMD5Update(&MD5Context, &MacData, sizeof(MacData));
            CryptMD5Update(&MD5Context, pSend, iSize);
            CryptMD5Final(&MD5Context, MacTemp, SSL3_MAC_MD5);

            CryptMD5Init(&MD5Context);
            CryptMD5Update(&MD5Context, pSecure->pClientMAC, SSL3_MAC_MD5);
            CryptMD5Update(&MD5Context, _SSL3_Pad2, SSL3_PAD_MD5);
            CryptMD5Update(&MD5Context, MacTemp, SSL3_MAC_MD5);
            CryptMD5Final(&MD5Context, pSend+iSize, SSL3_MAC_MD5);
            iSize += SSL3_MAC_MD5;
        }

        // append the sha1 mac
        if (pSecure->pCipher->uMac == SSL3_MAC_SHA)
        {
            CryptSha1T SHAContext;

            CryptSha1Init(&SHAContext);
            CryptSha1Update(&SHAContext, pSecure->pClientMAC, SSL3_MAC_SHA);
            CryptSha1Update(&SHAContext, _SSL3_Pad1, SSL3_PAD_SHA);
            CryptSha1Update(&SHAContext, (unsigned char *)&MacData, sizeof(MacData));
            CryptSha1Update(&SHAContext, pSend, iSize);
            CryptSha1Final(&SHAContext, MacTemp, SSL3_MAC_SHA);

            CryptSha1Init(&SHAContext);
            CryptSha1Update(&SHAContext, pSecure->pClientMAC, SSL3_MAC_SHA);
            CryptSha1Update(&SHAContext, _SSL3_Pad2, SSL3_PAD_SHA);
            CryptSha1Update(&SHAContext, MacTemp, SSL3_MAC_SHA);
            CryptSha1Final(&SHAContext, pSend+iSize, SSL3_MAC_SHA);
            iSize += SSL3_MAC_SHA;
        }

        // encrypt the data and the mac
        if (pSecure->pCipher->uEnc == SSL3_ENC_RC4)
        {
            CryptArc4Apply(&pSecure->WriteArc4, pSend, iSize);
        }
    }

    // set the record length
    pSecure->SendData[3] = (unsigned char)(iSize>>8);
    pSecure->SendData[4] = (unsigned char)(iSize>>0);

    // setup the send
    pSecure->iSendProg = 0;
    pSecure->iSendSize = iSize+SSL_MIN_PACKET;
    pSecure->uSendSeqn += 1;
    return(0);
}

/**
  \brief Validate a received SSL3 record and (once the cipher is active) decrypt it and check its MAC.
  \param pState  Module state.
  \return        Zero, or a negative error: -1 incomplete, -2 bad record type, -3 bad version,
                 -4 bad length, -5 bad MD5 MAC, -6 bad SHA1 MAC.
*/
// 0x832115E0
static int _RecvPacket(ProtoSSLRefT *pState)
{
    int iSize;
    SecureStateT *pSecure = pState->pSecure;

    // default to no data processed
    pSecure->iRecvBase = pSecure->iRecvSize;

    // make sure the record is complete
    if (pSecure->iRecvProg != pSecure->iRecvSize)
    {
        return(-1);
    }

    // validate the record type
    if ((pSecure->RecvData[0] < SSL3_REC_CIPHER) || (pSecure->RecvData[0] > SSL3_REC_APPLICATION))
    {
        return(-2);
    }

    // validate the version
    if ((pSecure->RecvData[1] != SSL3_VERSION_MAJOR) || (pSecure->RecvData[2] != SSL3_VERSION_MINOR))
    {
        return(-3);
    }

    // validate the length
    iSize = (pSecure->RecvData[3]<<8)|(pSecure->RecvData[4]<<0);
    if (pSecure->iRecvSize != iSize+SSL_MIN_PACKET)
    {
        return(-4);
    }

    // point at the data
    pSecure->iRecvBase = SSL_MIN_PACKET;

    // decrypt and check the mac once the server's cipher change has been received
    if ((pState->iState >= ST3_RECV_FINISH) && (pState->iState <= ST3_SECURE) && (pSecure->pCipher != NULL))
    {
        unsigned char MacTemp[20];
        struct
        {
            unsigned char uSeqn[8];
            unsigned char uType;
            unsigned char uLength[2];
        } MacData;

        // decrypt the data and the mac
        if (pSecure->pCipher->uEnc == SSL3_ENC_RC4)
        {
            CryptArc4Apply(&pSecure->ReadArc4, pSecure->RecvData+pSecure->iRecvBase, pSecure->iRecvSize-pSecure->iRecvBase);
        }

        // remove the mac from the data
        iSize = pSecure->iRecvSize-pSecure->iRecvBase;
        if (iSize < pSecure->pCipher->uMac)
        {
            return(-4);
        }
        iSize -= pSecure->pCipher->uMac;
        pSecure->iRecvSize = pSecure->iRecvBase+iSize;
        pSecure->iRecvProg = pSecure->iRecvSize;

        // the mac covers the sequence number, the record type and the data length
        MacData.uSeqn[0] = 0;
        MacData.uSeqn[1] = 0;
        MacData.uSeqn[2] = 0;
        MacData.uSeqn[3] = 0;
        MacData.uSeqn[4] = (unsigned char)((pSecure->uRecvSeqn>>24)&0xff);
        MacData.uSeqn[5] = (unsigned char)((pSecure->uRecvSeqn>>16)&0xff);
        MacData.uSeqn[6] = (unsigned char)((pSecure->uRecvSeqn>>8)&0xff);
        MacData.uSeqn[7] = (unsigned char)((pSecure->uRecvSeqn>>0)&0xff);
        MacData.uType = pSecure->RecvData[0];
        MacData.uLength[0] = (unsigned char)(iSize>>8);
        MacData.uLength[1] = (unsigned char)(iSize>>0);

        // check the md5 mac
        if (pSecure->pCipher->uMac == SSL3_MAC_MD5)
        {
            CryptMD5T MD5Context;

            CryptMD5Init(&MD5Context);
            CryptMD5Update(&MD5Context, pSecure->pServerMAC, SSL3_MAC_MD5);
            CryptMD5Update(&MD5Context, _SSL3_Pad1, SSL3_PAD_MD5);
            CryptMD5Update(&MD5Context, &MacData, sizeof(MacData));
            CryptMD5Update(&MD5Context, pSecure->RecvData+pSecure->iRecvBase, pSecure->iRecvSize-pSecure->iRecvBase);
            CryptMD5Final(&MD5Context, MacTemp, SSL3_MAC_MD5);

            CryptMD5Init(&MD5Context);
            CryptMD5Update(&MD5Context, pSecure->pServerMAC, SSL3_MAC_MD5);
            CryptMD5Update(&MD5Context, _SSL3_Pad2, SSL3_PAD_MD5);
            CryptMD5Update(&MD5Context, MacTemp, SSL3_MAC_MD5);
            CryptMD5Final(&MD5Context, MacTemp, SSL3_MAC_MD5);

            if (memcmp(MacTemp, pSecure->RecvData+pSecure->iRecvSize, SSL3_MAC_MD5) != 0)
            {
                NetPrintfCode("protossl: _RecvPacket: bad MD5 MAC\n");
                return(-5);
            }
        }

        // check the sha1 mac
        if (pSecure->pCipher->uMac == SSL3_MAC_SHA)
        {
            CryptSha1T SHAContext;

            CryptSha1Init(&SHAContext);
            CryptSha1Update(&SHAContext, pSecure->pServerMAC, SSL3_MAC_SHA);
            CryptSha1Update(&SHAContext, _SSL3_Pad1, SSL3_PAD_SHA);
            CryptSha1Update(&SHAContext, (unsigned char *)&MacData, sizeof(MacData));
            CryptSha1Update(&SHAContext, pSecure->RecvData+pSecure->iRecvBase, pSecure->iRecvSize-pSecure->iRecvBase);
            CryptSha1Final(&SHAContext, MacTemp, SSL3_MAC_SHA);

            CryptSha1Init(&SHAContext);
            CryptSha1Update(&SHAContext, pSecure->pServerMAC, SSL3_MAC_SHA);
            CryptSha1Update(&SHAContext, _SSL3_Pad2, SSL3_PAD_SHA);
            CryptSha1Update(&SHAContext, MacTemp, SSL3_MAC_SHA);
            CryptSha1Final(&SHAContext, MacTemp, SSL3_MAC_SHA);

            if (memcmp(MacTemp, pSecure->RecvData+pSecure->iRecvSize, SSL3_MAC_SHA) != 0)
            {
                NetPrintfCode("protossl: _RecvPacket: bad SHA MAC\n");
                return(-6);
            }
        }
    }

    // hash the handshake data for the finish messages (up to the server's finish)
    if ((pSecure->RecvData[0] == SSL3_REC_HANDSHAKE) && (pState->iState < ST3_RECV_FINISH))
    {
        CryptMD5Update(&pSecure->HandshakeMD5, pSecure->RecvData+pSecure->iRecvBase, pSecure->iRecvSize-pSecure->iRecvBase);
        CryptSha1Update(&pSecure->HandshakeSHA, pSecure->RecvData+pSecure->iRecvBase, pSecure->iRecvSize-pSecure->iRecvBase);
    }

    // advance the sequence number
    pSecure->uRecvSeqn += 1;
    return(0);
}

/**
  \brief Take the next handshake message from the received record if it has the given type.
  \param pState  Module state.
  \param uType   Wanted message type (SSL3_MSG_*).
  \return        The message body, or NULL if the next message has another type or is too long.
*/
// 0x83211B88
static const void *_RecvHandshake(ProtoSSLRefT *pState, unsigned char uType)
{
    int iSize;
    SecureStateT *pSecure = pState->pSecure;
    unsigned char *pRecv = pSecure->RecvData+pSecure->iRecvBase;

    // check the message type
    if (pRecv[0] != uType)
    {
        return(NULL);
    }

    // make sure the message fits in the record
    iSize = (pRecv[1]<<16)|(pRecv[2]<<8)|(pRecv[3]<<0);
    if ((pSecure->iRecvBase+SSL3_MSG_HEADER_SIZE+iSize) > pSecure->iRecvSize)
    {
        NetPrintfCode("protossl: _RecvHandshake: packet at base %d is too long (%d vs %d)\n", pSecure->iRecvBase, iSize, pSecure->iRecvSize-pSecure->iRecvBase-SSL3_MSG_HEADER_SIZE);
        return(NULL);
    }

    // consume the message
    pSecure->iRecvBase += iSize+SSL3_MSG_HEADER_SIZE;
    return(pRecv+SSL3_MSG_HEADER_SIZE);
}

/**
  \brief Decrypt a certificate signature with a certificate authority's public key and copy out the
         hash at the end of the decrypted block.
  \param pCert          Certificate authority.
  \param pEncryptedSig  Signature.
  \param uSigLen        Size of the signature.
  \param pHash          Receives the hash.
  \param uHashLen       Size of the hash.
*/
// 0x83213388
static void _ExtractSignedHash(const ProtoSSLCACertT *pCert, unsigned char *pEncryptedSig, unsigned int uSigLen, unsigned char *pHash, unsigned int uHashLen)
{
    CryptRSAT RSA;
    // the decrypted block is the signature length rounded down to even, the hash at its end
    unsigned int uHashOffset = (uSigLen&~1)-uHashLen;

    CryptRSAInit(&RSA, pCert->pModulus, pCert->uModulusSize, pCert->strExponent, sizeof(pCert->strExponent));
    CryptRSAInitSignature(&RSA, pEncryptedSig, uSigLen);
    CryptRSAEncrypt(&RSA);
    memcpy(pHash, RSA.EncryptBlock+uHashOffset, uHashLen);
}

/**
  \brief Parse an ASN.1 tag and length header.
  \param pData  Data to parse.
  \param pLast  End of the data.
  \param pType  Receives the tag (may be NULL).
  \param pSize  Receives the length (may be NULL).
  \return       Pointer to the contents, or NULL at the end of the data.
*/
// 0x83213450
static const unsigned char *_ParseHeader(const unsigned char *pData, const unsigned char *pLast, int *pType, int *pSize)
{
    int iCnt;
    unsigned int uLen;

    // reset the output
    if (pSize != NULL)
    {
        *pSize = 0;
    }
    if (pType != NULL)
    {
        *pType = 0;
    }

    // handle end of data
    if (pData == NULL)
    {
        return(NULL);
    }
    if (pData == pLast)
    {
        return(NULL);
    }

    // get the type
    if (pType != NULL)
    {
        *pType = *pData;
    }
    pData += 1;
    if (pData == pLast)
    {
        return(NULL);
    }

    // get the length; above 127 the low bits give the number of length bytes that follow
    uLen = *pData++;
    if (uLen > 127)
    {
        for (iCnt = (uLen & 127), uLen = 0; iCnt > 0; --iCnt)
        {
            if (pData == pLast)
            {
                return(NULL);
            }
            uLen = (uLen << 8) | *pData++;
        }
    }

    // save the size
    if (pSize != NULL)
    {
        *pSize = uLen;
    }
    return(pData);
}

/**
  \brief Identify an ASN.1 object identifier.
  \param pData  Object identifier data.
  \param iSize  Size of the data.
  \return       The object type (ASN_OBJ_*), ASN_OBJ_NONE if unknown.
*/
// 0x832135E0
static int _ParseObject(const unsigned char *pData, int iSize)
{
    int iType = ASN_OBJ_NONE;
    int iIndex;

    // locate the matching type
    for (iIndex = 0; _SSL_ObjectList[iIndex].iType != ASN_OBJ_NONE; ++iIndex)
    {
        if ((iSize >= _SSL_ObjectList[iIndex].iSize) && (memcmp(pData, _SSL_ObjectList[iIndex].strData, _SSL_ObjectList[iIndex].iSize) == 0))
        {
            // save the type and return it
            iType = _SSL_ObjectList[iIndex].iType;
            break;
        }
    }
    return(iType);
}

/**
  \brief Copy an ASN.1 string into a terminated buffer.
  \param pData    String data.
  \param iSize    Size of the data.
  \param pString  Output buffer.
  \param iLength  Size of the output buffer.
*/
// 0x832136E0
static void _ParseString(const unsigned char *pData, int iSize, char *pString, int iLength)
{
    for (; (iSize > 0) && (iLength > 1); --iSize, --iLength)
    {
        *pString++ = *pData++;
    }
    if (iLength > 0)
    {
        *pString = 0;
    }
}

/**
  \brief Parse an X.509 certificate, check that its subject is the host we connect to and that it
         is signed by one of the built-in certificate authorities.
  \param pState  Module state (the host name to match).
  \param pCert   Receives the parsed certificate.
  \param pData   Certificate data (DER).
  \param iSize   Size of the data.
  \return        Zero if the certificate is valid, else a negative error (the step that failed).
*/
// 0x832125C8
static int _ParseCertificate(ProtoSSLRefT *pState, X509CertificateT *pCert, const unsigned char *pData, int iSize)
{
    int iType;
    int iObjType;
    const unsigned char *pInfSkip;
    const unsigned char *pSigSkip;
    const unsigned char *pIssSkip;
    const unsigned char *pSubSkip;
    const unsigned char *pKeySkip;
    const unsigned char *pHashableCertStart;
    const unsigned char *pLast = pData+iSize;
    unsigned int uHashableCertLen;
    unsigned int uHashLen;
    unsigned char strHash[20];
    unsigned char strSigHash[20];
    const ProtoSSLCACertT *pCACert;

    // clear the certificate
    memset(pCert, 0, sizeof(*pCert));

    // process the base sequence
    if (((pData = _ParseHeader(pData, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-1);
    }

    // the signature covers the info sequence, header included
    pHashableCertStart = pData;

    // process the info sequence
    if (((pData = _ParseHeader(pData, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-2);
    }
    uHashableCertLen = iSize+4;
    pInfSkip = pData+iSize;

    // skip any non-integer tag (the optional version)
    if (*pData != ASN_TYPE_INTEGER+ASN_PRIMITIVE)
    {
        if ((pData = _ParseHeader(pData, pLast, NULL, &iSize)) == NULL)
        {
            return(-3);
        }
        pData += iSize;
    }

    // grab the serial number
    if (((pData = _ParseHeader(pData, pInfSkip, &iType, &iSize)) == NULL) || (iSize < 0) || (iSize > sizeof(pCert->SerialData)))
    {
        return(-4);
    }
    pCert->iSerialSize = iSize;
    memcpy(pCert->SerialData, pData, iSize);
    pData += iSize;

    // find the signature algorithm
    if (((pData = _ParseHeader(pData, pInfSkip, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-5);
    }
    pSigSkip = pData+iSize;
    if (((pData = _ParseHeader(pData, pInfSkip, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_OBJECT+ASN_PRIMITIVE))
    {
        return(-6);
    }
    pCert->iSigType = _ParseObject(pData, iSize);
    if (pCert->iSigType == ASN_OBJ_NONE)
    {
        NetPrintfCode("protossl: unsupported signature algorithm\n");
        return(-7);
    }
    pData += iSize;

    // find the issuer sequence
    if (((pData = _ParseHeader(pSigSkip, pInfSkip, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-8);
    }
    pIssSkip = pData+iSize;

    // parse the issuer names
    iObjType = ASN_OBJ_NONE;
    while ((pData = _ParseHeader(pData, pIssSkip, &iType, &iSize)) != NULL)
    {
        // step into the sequence and set wrappers, read everything else
        if ((iType != ASN_TYPE_SEQN+ASN_CONSTRUCT) && (iType != ASN_TYPE_SET+ASN_CONSTRUCT))
        {
            // remember the object type
            if (iType == ASN_TYPE_OBJECT+ASN_PRIMITIVE)
            {
                iObjType = _ParseObject(pData, iSize);
            }

            // a string is the value of the object before it
            if ((iType == ASN_TYPE_PRINTSTR+ASN_PRIMITIVE) || (iType == ASN_TYPE_T61+ASN_PRIMITIVE))
            {
                if (iObjType == ASN_OBJ_COUNTRY)
                {
                    _ParseString(pData, iSize, pCert->Issuer.strCountry, sizeof(pCert->Issuer.strCountry));
                }
                if (iObjType == ASN_OBJ_STATE)
                {
                    _ParseString(pData, iSize, pCert->Issuer.strState, sizeof(pCert->Issuer.strState));
                }
                if (iObjType == ASN_OBJ_CITY)
                {
                    _ParseString(pData, iSize, pCert->Issuer.strCity, sizeof(pCert->Issuer.strCity));
                }
                if (iObjType == ASN_OBJ_ORGANIZATION)
                {
                    _ParseString(pData, iSize, pCert->Issuer.strOrg, sizeof(pCert->Issuer.strOrg));
                }
                if (iObjType == ASN_OBJ_UNIT)
                {
                    _ParseString(pData, iSize, pCert->Issuer.strUnit, sizeof(pCert->Issuer.strUnit));
                }
                if (iObjType == ASN_OBJ_COMMON)
                {
                    _ParseString(pData, iSize, pCert->Issuer.strCommon, sizeof(pCert->Issuer.strCommon));
                }
                iObjType = ASN_OBJ_NONE;
            }

            // skip the data
            pData += iSize;
        }
    }

    // parse the validity dates
    if (((pData = _ParseHeader(pIssSkip, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-9);
    }
    if (((pData = _ParseHeader(pData, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_UTCTIME+ASN_PRIMITIVE))
    {
        return(-10);
    }
    _ParseString(pData, iSize, pCert->strGoodFrom, sizeof(pCert->strGoodFrom));
    pData += iSize;
    if (((pData = _ParseHeader(pData, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_UTCTIME+ASN_PRIMITIVE))
    {
        return(-11);
    }
    _ParseString(pData, iSize, pCert->strGoodTill, sizeof(pCert->strGoodTill));
    pData += iSize;

    // find the subject sequence
    if (((pData = _ParseHeader(pData, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-12);
    }
    pSubSkip = pData+iSize;

    // parse the subject names
    iObjType = ASN_OBJ_NONE;
    while ((pData = _ParseHeader(pData, pSubSkip, &iType, &iSize)) != NULL)
    {
        // step into the sequence and set wrappers, read everything else
        if ((iType != ASN_TYPE_SEQN+ASN_CONSTRUCT) && (iType != ASN_TYPE_SET+ASN_CONSTRUCT))
        {
            // remember the object type
            if (iType == ASN_TYPE_OBJECT+ASN_PRIMITIVE)
            {
                iObjType = _ParseObject(pData, iSize);
            }

            // a string is the value of the object before it
            if ((iType == ASN_TYPE_PRINTSTR+ASN_PRIMITIVE) || (iType == ASN_TYPE_T61+ASN_PRIMITIVE))
            {
                if (iObjType == ASN_OBJ_COUNTRY)
                {
                    _ParseString(pData, iSize, pCert->Subject.strCountry, sizeof(pCert->Subject.strCountry));
                }
                if (iObjType == ASN_OBJ_STATE)
                {
                    _ParseString(pData, iSize, pCert->Subject.strState, sizeof(pCert->Subject.strState));
                }
                if (iObjType == ASN_OBJ_CITY)
                {
                    _ParseString(pData, iSize, pCert->Subject.strCity, sizeof(pCert->Subject.strCity));
                }
                if (iObjType == ASN_OBJ_ORGANIZATION)
                {
                    _ParseString(pData, iSize, pCert->Subject.strOrg, sizeof(pCert->Subject.strOrg));
                }
                if (iObjType == ASN_OBJ_UNIT)
                {
                    _ParseString(pData, iSize, pCert->Subject.strUnit, sizeof(pCert->Subject.strUnit));
                }
                if (iObjType == ASN_OBJ_COMMON)
                {
                    _ParseString(pData, iSize, pCert->Subject.strCommon, sizeof(pCert->Subject.strCommon));
                }
                iObjType = ASN_OBJ_NONE;
            }

            // skip the data
            pData += iSize;
        }
    }

    // parse the public key info: the key algorithm
    if (((pData = _ParseHeader(pSubSkip, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-13);
    }
    if (((pData = _ParseHeader(pData, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-14);
    }
    pKeySkip = pData+iSize;
    if (((pData = _ParseHeader(pData, pKeySkip, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_OBJECT+ASN_PRIMITIVE))
    {
        return(-15);
    }
    pCert->iKeyType = _ParseObject(pData, iSize);

    // the public key bit string (its first byte is the count of unused bits)
    if (((pData = _ParseHeader(pKeySkip, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_BITSTRING+ASN_PRIMITIVE) || (iSize < 1) || (iSize > sizeof(pCert->KeyData)))
    {
        return(-16);
    }
    pCert->iKeySize = iSize-1;
    memcpy(pCert->KeyData, pData+1, iSize-1);
    pData += iSize;

    // the certificate's signature algorithm (this version has no step -17)
    if (((pData = _ParseHeader(pInfSkip, pSigSkip, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
    {
        return(-18);
    }
    pSigSkip = pData+iSize;
    if (((pData = _ParseHeader(pData, pSigSkip, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_OBJECT+ASN_PRIMITIVE))
    {
        return(-19);
    }
    pCert->iSigType = _ParseObject(pData, iSize);

    // the signature bit string
    if (((pData = _ParseHeader(pSigSkip, pLast, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_BITSTRING+ASN_PRIMITIVE) || (iSize-1 < 0) || (iSize-1 > sizeof(pCert->SigData)))
    {
        return(-20);
    }
    pCert->iSigSize = iSize-1;
    memcpy(pCert->SigData, pData+1, iSize-1);
    pData += iSize;

    // extract the rsa modulus and exponent from the public key
    if (pCert->iKeyType == ASN_OBJ_RSA_PKCS_KEY)
    {
        if (((pData = _ParseHeader(pCert->KeyData, pCert->KeyData+pCert->iKeySize, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_SEQN+ASN_CONSTRUCT))
        {
            return(-21);
        }

        // the modulus, without a leading zero
        if (((pData = _ParseHeader(pData, pCert->KeyData+pCert->iKeySize, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_INTEGER+ASN_PRIMITIVE) || (iSize < 4) || (iSize > sizeof(pCert->KeyModData)))
        {
            return(-22);
        }
        if (*pData == 0)
        {
            pCert->iKeyModSize = iSize-1;
            memcpy(pCert->KeyModData, pData+1, iSize-1);
        }
        else
        {
            pCert->iKeyModSize = iSize;
            memcpy(pCert->KeyModData, pData, iSize);
        }
        pData += iSize;

        // the exponent, without a leading zero
        if (((pData = _ParseHeader(pData, pCert->KeyData+pCert->iKeySize, &iType, &iSize)) == NULL) || (iType != ASN_TYPE_INTEGER+ASN_PRIMITIVE) || (iSize < 1) || (iSize > sizeof(pCert->KeyExpData)))
        {
            return(-23);
        }
        if (*pData == 0)
        {
            pCert->iKeyExpSize = iSize-1;
            memcpy(pCert->KeyExpData, pData+1, iSize-1);
        }
        else
        {
            pCert->iKeyExpSize = iSize;
            memcpy(pCert->KeyExpData, pData, iSize);
        }
        pData += iSize;
    }

    // the certificate must be for the host we connect to
    if (strcmp(pState->strHost, pCert->Subject.strCommon) != 0)
    {
        NetPrintfCode("protossl: subject mismatch %s != %s\n", pState->strHost, pCert->Subject.strCommon);
        return(-24);
    }

    // find the certificate authority that issued it (the unit is not compared)
    for (pCACert = _ProtoSSL_CACerts; pCACert->Issuer.pCountry != NULL; ++pCACert)
    {
        if ((strcmp(pCACert->Issuer.pCountry, pCert->Issuer.strCountry) == 0) &&
            (strcmp(pCACert->Issuer.pState, pCert->Issuer.strState) == 0) &&
            (strcmp(pCACert->Issuer.pCity, pCert->Issuer.strCity) == 0) &&
            (strcmp(pCACert->Issuer.pOrg, pCert->Issuer.strOrg) == 0) &&
            (strcmp(pCACert->Issuer.pCommon, pCert->Issuer.strCommon) == 0))
        {
            break;
        }
    }
    if (pCACert->Issuer.pCountry == NULL)
    {
        NetPrintfCode("protossl: -25\n");
        return(-25);
    }
    if (pCACert->uModulusSize != pCert->iSigSize)
    {
        NetPrintfCode("protossl: modulus size mismatch\n");
        return(-26);
    }

    // hash the certificate info
    switch (pCert->iSigType)
    {
        case ASN_OBJ_RSA_PKCS_MD5:
        {
            CryptMD5T MD5;

            CryptMD5Init(&MD5);
            CryptMD5Update(&MD5, pHashableCertStart, uHashableCertLen);
            uHashLen = SSL3_MAC_MD5;
            CryptMD5Final(&MD5, strHash, uHashLen);
            break;
        }

        case ASN_OBJ_RSA_PKCS_SHA1:
        {
            CryptSha1T Sha1;

            CryptSha1Init(&Sha1);
            CryptSha1Update(&Sha1, pHashableCertStart, uHashableCertLen);
            uHashLen = SSL3_MAC_SHA;
            CryptSha1Final(&Sha1, strHash, uHashLen);
            break;
        }

        default:
            NetPrintfCode("protossl: unknown signature algorithm, should never get here\n");
            uHashLen = 0;
            break;
    }

    // compare it with the hash in the signature
    _ExtractSignedHash(pCACert, pCert->SigData, pCert->iSigSize, strSigHash, uHashLen);
    if (memcmp(strHash, strSigHash, uHashLen) != 0)
    {
        NetPrintfCode("protossl: signature hash mismatch\n");
        return(-27);
    }
    return(0);
}

/*** Public Functions *************************************************************************/

/**
  \brief Allocate a ProtoSSL module state in the current memory group.
  \return  The module state, or NULL if out of memory.
*/
// 0x83210350
ProtoSSLRefT *ProtoSSLCreate(void)
{
    ProtoSSLRefT *pState;
    int iMemGroup;

    // query current mem group data
    iMemGroup = DirtyMemGroupQuery();

    // allocate the module state
    pState = (ProtoSSLRefT *)DirtyMemAlloc(sizeof(*pState), PROTOSSL_MEMID, iMemGroup);
    if (pState == NULL)
    {
        NetPrintfCode("protossl: could not allocate module state\n");
        return(NULL);
    }
    memset(pState, 0, sizeof(*pState));

    // save the mem group
    pState->iMemGroup = iMemGroup;
    return(pState);
}

/**
  \brief Reset the connection to the unconnected state (frees the secure state).
  \param pState  Module state.
*/
// 0x832103E8
void ProtoSSLReset(ProtoSSLRefT *pState)
{
    _ResetState(pState, 0);
}

/**
  \brief Disconnect and free the module state.
  \param pState  Module state.
*/
// 0x83210770
void ProtoSSLDestroy(ProtoSSLRefT *pState)
{
    // reset to unsecure state (closes the socket, frees the secure state)
    _ResetState(pState, 0);

    // free the module state
    DirtyMemFree(pState, PROTOSSL_MEMID, pState->iMemGroup);
}

/**
  \brief Accept an incoming connection on a listening state (unsecure only).
  \param pState    Listening module state.
  \param iSecure   Must be zero (no secure server support).
  \param pAddr     Receives the peer address.
  \param pAddrlen  Size of pAddr in and out.
  \return          The module state of the new connection, or NULL.
*/
// 0x832107B8
ProtoSSLRefT *ProtoSSLAccept(ProtoSSLRefT *pState, int iSecure, struct sockaddr *pAddr, int *pAddrlen)
{
    ProtoSSLRefT *pClient;
    SocketT *pSocket;

    // no secure server support
    if (iSecure != 0)
    {
        return(NULL);
    }

    // accept the connection
    pSocket = SocketAccept(pState->pSock, pAddr, pAddrlen);
    if (pSocket == NULL)
    {
        return(NULL);
    }

    // create a state for it
    pClient = ProtoSSLCreate();
    if (pClient == NULL)
    {
        SocketClose(pSocket);
        return(NULL);
    }

    // set up the unsecure connection
    pClient->pSock = pSocket;
    memcpy(&pClient->PeerAddr, pAddr, *pAddrlen);
    pClient->iState = ST_UNSECURE;
    return(pClient);
}

/**
  \brief Open a new TCP socket and bind it to a local address (for ProtoSSLListen).
  \param pState    Module state.
  \param pAddr     Local address.
  \param iAddrlen  Size of pAddr.
  \return          SocketBind's result, or SOCKERR_OTHER if no socket could be opened.
*/
// 0x83210898
int ProtoSSLBind(ProtoSSLRefT *pState, const struct sockaddr *pAddr, int iAddrlen)
{
    int iResult;

    // close any previous socket
    if (pState->pSock != NULL)
    {
        SocketClose(pState->pSock);
    }

    // create the socket
    pState->pSock = SocketOpen(AF_INET, SOCK_STREAM, 0);
    if (pState->pSock == NULL)
    {
        return(SOCKERR_OTHER);
    }

    // do the bind
    iResult = SocketBind(pState->pSock, pAddr, iAddrlen);
    return(iResult);
}

/**
  \brief Start a connection to a server (secure or plain); ProtoSSLUpdate drives it.
  \param pState   Module state.
  \param iSecure  Nonzero for an SSL connection.
  \param pAddr    Server name or address text, optionally followed by ":port".
  \param uAddr    Server address, used if pAddr gives none.
  \param iPort    Server port, used if pAddr gives none.
  \return         SOCKERR_NONE, or a negative SOCKERR_* error.
*/
// 0x83210940
int ProtoSSLConnect(ProtoSSLRefT *pState, int iSecure, const char *pAddr, unsigned int uAddr, int iPort)
{
    int iIndex;
    int iError;

    // reset connection state
    iError = _ResetState(pState, iSecure);
    if (iError != SOCKERR_NONE)
    {
        return(iError);
    }

    // allocate the socket
    pState->pSock = SocketOpen(AF_INET, SOCK_STREAM, 0);
    if (pState->pSock == NULL)
    {
        return(SOCKERR_NORSRC);
    }

    // init peer structure
    SockaddrInit(&pState->PeerAddr, AF_INET);

    // handle default address case
    if (pAddr == NULL)
    {
        pAddr = "";
    }

    // parse the address string
    for (iIndex = 0; (pAddr[iIndex] != 0) && (pAddr[iIndex] != ':') && ((unsigned)iIndex < sizeof(pState->strHost)-1); ++iIndex)
    {
        // copy over to host
        pState->strHost[iIndex] = pAddr[iIndex];
    }
    pState->strHost[iIndex] = 0;

    // attempt to set host address
    SockaddrInSetAddrText(&pState->PeerAddr, pState->strHost);
    if (SockaddrInGetAddr(&pState->PeerAddr) == 0)
    {
        SockaddrInSetAddr(&pState->PeerAddr, uAddr);
    }

    // attempt to set peer address
    if (pAddr[iIndex] == ':')
    {
        SockaddrInSetPort(&pState->PeerAddr, atoi(pAddr+iIndex+1));
    }
    else
    {
        SockaddrInSetPort(&pState->PeerAddr, iPort);
    }

    // see if we need to start DNS request
    if (SockaddrInGetAddr(&pState->PeerAddr) == 0)
    {
        // do dns lookup prior to connect
        pState->pHost = SocketLookup(pState->strHost, 30*1000);
        pState->iState = ST_ADDR;
    }
    else
    {
        // set to connect state
        pState->iState = ST_CONN;
    }
    return(SOCKERR_NONE);
}

/**
  \brief Listen for connections on the bound socket.
  \param pState    Module state.
  \param iBacklog  Listen backlog.
  \return          SocketListen's result.
*/
// 0x83210C70
int ProtoSSLListen(ProtoSSLRefT *pState, int iBacklog)
{
    int iResult;

    iResult = SocketListen(pState->pSock, iBacklog);
    return(iResult);
}

/**
  \brief Close the connection (keeps the secure state for a reconnect).
  \param pState  Module state.
  \return        SOCKERR_NONE.
*/
// 0x83210CC0
int ProtoSSLDisconnect(ProtoSSLRefT *pState)
{
    if (DEBUG_ENC_PERF)
    {
        NetPrintfCode("protossl: SSL Perf: closed %dms\n", NetTick()-pState->pSecure->uTimer);
        pState->pSecure->uTimer = 0;
    }

    // reset the connection, keeping a secure state if there is one
    _ResetState(pState, pState->pSecure != NULL);
    return(SOCKERR_NONE);
}

/*** Private Functions: handshake steps *******************************************************/

/**
  \brief Send the ClientHello: SSL 3.0, the client random, no session id, the supported cipher
         suites and the null compression method.
  \param pState  Module state.
  \return        The next state (ST3_RECV_HELLO).
*/
// 0x83211CB8
static int _ProtoSSLUpdateSendClientHello(ProtoSSLRefT *pState)
{
    int iResult;
    unsigned char strHead[4];
    unsigned char strBody[256];
    unsigned char *pData = strBody;
    SecureStateT *pSecure = pState->pSecure;

    // set the version
    *pData++ = SSL3_VERSION_MAJOR;
    *pData++ = SSL3_VERSION_MINOR;

    // set the client random
    _GenerateRandom(pSecure->ClientRandom, sizeof(pSecure->ClientRandom), &pSecure->ReadArc4);
    memcpy(pData, pSecure->ClientRandom, sizeof(pSecure->ClientRandom));
    pData += sizeof(pSecure->ClientRandom);

    // no session id
    *pData++ = 0;

    // add the cipher suites: two bytes of length, two bytes per suite
    *pData++ = 0;
    *pData++ = sizeof(_SSL3_CipherSuite)/sizeof(_SSL3_CipherSuite[0])*2;
    for (iResult = 0; iResult < (signed)(sizeof(_SSL3_CipherSuite)/sizeof(_SSL3_CipherSuite[0])); ++iResult)
    {
        *pData++ = _SSL3_CipherSuite[iResult].uIdent[0];
        *pData++ = _SSL3_CipherSuite[iResult].uIdent[1];
    }

    // add the compression methods: one, null
    *pData++ = 1;
    *pData++ = 0;

    // setup the header
    strHead[0] = SSL3_MSG_CLIENT_HELLO;
    strHead[1] = 0;
    strHead[2] = (unsigned char)((pData-strBody)>>8);
    strHead[3] = (unsigned char)((pData-strBody)>>0);

    // send the packet
    _SendPacket(pState, SSL3_REC_HANDSHAKE, strHead, sizeof(strHead), strBody, pData-strBody);
    return(ST3_RECV_HELLO);
}

/**
  \brief Process the ServerHello: check the version, save the server random and look up the cipher
         suite the server picked.
  \param pState  Module state.
  \param pData   Message body.
  \return        The next state (ST3_RECV_HELLO), or ST_FAIL_SECURE.
*/
// 0x83212328
static int _ProtoSSLUpdateRecvServerHello(ProtoSSLRefT *pState, const unsigned char *pData)
{
    int iIndex;
    SecureStateT *pSecure = pState->pSecure;

    // validate the version
    if ((pData[0] != SSL3_VERSION_MAJOR) || (pData[1] != SSL3_VERSION_MINOR))
    {
        NetPrintfCode("protossl: _ServerHello: version %d,%d\n", pData[0], pData[1]);
        return(ST_FAIL_SECURE);
    }
    pData += 2;

    // save the server random
    memcpy(pSecure->ServerRandom, pData, sizeof(pSecure->ServerRandom));
    pData += sizeof(pSecure->ServerRandom);

    // skip the session id
    pData += pData[0]+1;

    // find the selected cipher suite (none if unsupported)
    pSecure->pCipher = NULL;
    for (iIndex = 0; iIndex < (signed)(sizeof(_SSL3_CipherSuite)/sizeof(_SSL3_CipherSuite[0])); ++iIndex)
    {
        if ((pData[0] == _SSL3_CipherSuite[iIndex].uIdent[0]) && (pData[1] == _SSL3_CipherSuite[iIndex].uIdent[1]))
        {
            pSecure->pCipher = &_SSL3_CipherSuite[iIndex];
            break;
        }
    }
    return(ST3_RECV_HELLO);
}

/**
  \brief Process the server Certificate message: parse and validate the first certificate.
  \param pState  Module state.
  \param pData   Message body.
  \return        The next state (ST3_RECV_HELLO), ST_FAIL_SECURE or ST_FAIL_CERT.
*/
// 0x832124A8
static int _ProtoSSLUpdateRecvServerCert(ProtoSSLRefT *pState, const unsigned char *pData)
{
    int iSize1;
    int iSize2;
    int iParse;
    SecureStateT *pSecure = pState->pSecure;

    // get the size of the certificate list and of the first certificate
    iSize1 = (pData[0]<<16)|(pData[1]<<8)|(pData[2]<<0);
    iSize2 = (pData[3]<<16)|(pData[4]<<8)|(pData[5]<<0);
    if (iSize2 > iSize1-3)
    {
        NetPrintfCode("protossl: _ServerCert: first certificate is larger than envelope (%d/%d)\n", iSize1, iSize2);
        return(ST_FAIL_SECURE);
    }

    // parse and validate the certificate
    iParse = _ParseCertificate(pState, &pSecure->Cert, pData+6, iSize2);
    if (iParse < 0)
    {
        NetPrintfCode("protossl: _ServerCert: x509 cert invalid (error=%d)\n", iParse);
        return(ST_FAIL_CERT);
    }
    return(ST3_RECV_HELLO);
}

/**
  \brief Process a ServerKeyExchange: only accepted for an RSA key.
  \param pState  Module state.
  \param pData   Message body.
  \return        The next state (ST3_RECV_HELLO), or ST_FAIL_SECURE.
*/
// 0x83213788
static int _ProtoSSLUpdateRecvServerKey(ProtoSSLRefT *pState, const unsigned char *pData)
{
    if (pData[0] != SSL3_KEY_RSA)
    {
        NetPrintfCode("protossl: _ServerKey: wrong key alg %d\n", pData[0]);
        return(ST_FAIL_SECURE);
    }
    return(ST3_RECV_HELLO);
}

/**
  \brief Process the ServerHelloDone.
  \param pState  Module state.
  \param pData   Message body.
  \return        The next state (ST3_SEND_KEY).
*/
// 0x832137E8
static int _ProtoSSLUpdateRecvServerDone(ProtoSSLRefT *pState, const unsigned char *pData)
{
    return(ST3_SEND_KEY);
}

/**
  \brief Send the ClientKeyExchange: make the premaster key, encrypt it with the server's public
         key, derive the master secret and the key block (SSL3 MD5/SHA1 construction) and assign
         the MAC secrets and RC4 keys.
  \param pState  Module state.
  \return        The next state (ST3_SEND_CHANGE).
*/
// 0x83213818
static int _ProtoSSLUpdateSendClientKey(ProtoSSLRefT *pState)
{
    int iLoop;
    CryptRSAT RSAContext;
    CryptMD5T MD5Context;
    CryptSha1T SHA1Context;
    unsigned char *pData;
    unsigned char strHead[4];
    unsigned char strBody[256];
    SecureStateT *pSecure = pState->pSecure;

    // build the premaster key: the version, then random data
    _GenerateRandom(pSecure->PreMasterKey, sizeof(pSecure->PreMasterKey), &pSecure->ReadArc4);
    pSecure->PreMasterKey[0] = SSL3_VERSION_MAJOR;
    pSecure->PreMasterKey[1] = SSL3_VERSION_MINOR;

    // encrypt the premaster key with the server's public key
    CryptRSAInit(&RSAContext, pSecure->Cert.KeyModData, pSecure->Cert.iKeyModSize, pSecure->Cert.KeyExpData, pSecure->Cert.iKeyExpSize);
    CryptRSAInitMaster(&RSAContext, pSecure->PreMasterKey, sizeof(pSecure->PreMasterKey));
    CryptRSAEncrypt(&RSAContext);

    // master secret: md5(premaster + sha("A", "BB", "CCC" + premaster + client random + server random))
    for (iLoop = 0; iLoop < 3; ++iLoop)
    {
        CryptMD5Init(&MD5Context);
        CryptMD5Update(&MD5Context, pSecure->PreMasterKey, sizeof(pSecure->PreMasterKey));
        CryptSha1Init(&SHA1Context);
        strBody[0] = strBody[1] = strBody[2] = 'A'+iLoop;
        CryptSha1Update(&SHA1Context, strBody, iLoop+1);
        CryptSha1Update(&SHA1Context, pSecure->PreMasterKey, sizeof(pSecure->PreMasterKey));
        CryptSha1Update(&SHA1Context, pSecure->ClientRandom, sizeof(pSecure->ClientRandom));
        CryptSha1Update(&SHA1Context, pSecure->ServerRandom, sizeof(pSecure->ServerRandom));
        CryptSha1Final(&SHA1Context, strBody, SSL3_MAC_SHA);
        CryptMD5Update(&MD5Context, strBody, SSL3_MAC_SHA);
        CryptMD5Final(&MD5Context, pSecure->MasterKey+(iLoop*SSL3_MAC_MD5), SSL3_MAC_MD5);
    }

    // the premaster key is no longer needed
    memset(pSecure->PreMasterKey, 0, sizeof(pSecure->PreMasterKey));

    // key block: md5(master + sha("A", "BB", ... + master + server random + client random))
    for (iLoop = 0; iLoop < (signed)(sizeof(pSecure->KeyBlock)/SSL3_MAC_MD5); ++iLoop)
    {
        CryptMD5Init(&MD5Context);
        CryptMD5Update(&MD5Context, pSecure->MasterKey, sizeof(pSecure->MasterKey));
        CryptSha1Init(&SHA1Context);
        memset(strBody, 'A'+iLoop, iLoop+1);
        CryptSha1Update(&SHA1Context, strBody, iLoop+1);
        CryptSha1Update(&SHA1Context, pSecure->MasterKey, sizeof(pSecure->MasterKey));
        CryptSha1Update(&SHA1Context, pSecure->ServerRandom, sizeof(pSecure->ServerRandom));
        CryptSha1Update(&SHA1Context, pSecure->ClientRandom, sizeof(pSecure->ClientRandom));
        CryptSha1Final(&SHA1Context, strBody, SSL3_MAC_SHA);
        CryptMD5Update(&MD5Context, strBody, SSL3_MAC_SHA);
        CryptMD5Final(&MD5Context, pSecure->KeyBlock+(iLoop*SSL3_MAC_MD5), SSL3_MAC_MD5);
    }

    // carve the key block: client mac secret, server mac secret, client key, server key
    pData = pSecure->KeyBlock;
    pSecure->pClientMAC = pData;
    pData += pSecure->pCipher->uMac;
    pSecure->pServerMAC = pData;
    pData += pSecure->pCipher->uMac;
    pSecure->pClientKey = pData;
    pData += SSL3_KEYLEN_128;
    pSecure->pServerKey = pData;
    pData += SSL3_KEYLEN_128;

    // setup the header
    strHead[0] = SSL3_MSG_CLIENT_KEY;
    strHead[1] = 0;
    strHead[2] = (unsigned char)(pSecure->Cert.iKeyModSize>>8);
    strHead[3] = (unsigned char)(pSecure->Cert.iKeyModSize>>0);

    // send the encrypted premaster key
    _SendPacket(pState, SSL3_REC_HANDSHAKE, strHead, sizeof(strHead), RSAContext.EncryptBlock, pSecure->Cert.iKeyModSize);
    return(ST3_SEND_CHANGE);
}

/**
  \brief Send the ChangeCipherSpec and start encrypting with the client key.
  \param pState  Module state.
  \return        The next state (ST3_SEND_FINISH).
*/
// 0x83213BD8
static int _ProtoSSLUpdateSendChange(ProtoSSLRefT *pState)
{
    unsigned char strHead[4];
    SecureStateT *pSecure = pState->pSecure;

    // set up the write cipher
    CryptArc4Init(&pSecure->WriteArc4, pSecure->pClientKey, SSL3_KEYLEN_128, 1);

    // send the change cipher spec
    strHead[0] = 1;
    _SendPacket(pState, SSL3_REC_CIPHER, strHead, 1, NULL, 0);

    // the first encrypted record has sequence number zero
    pSecure->uSendSeqn = 0;
    return(ST3_SEND_FINISH);
}

/**
  \brief Send the client Finished message: the SSL3 MD5 and SHA1 hashes of the handshake with
         the "CLNT" sender and the master secret.
  \param pState  Module state.
  \return        The next state (ST3_RECV_CHANGE).
*/
// 0x83213C90
static int _ProtoSSLUpdateSendClientFinish(ProtoSSLRefT *pState)
{
    unsigned char strHead[4];
    unsigned char strBody[256];
    CryptMD5T MD5Context;
    CryptSha1T SHAContext;
    unsigned char MacTemp[20];
    SecureStateT *pSecure = pState->pSecure;

    // md5(master + pad2 + md5(handshake + sender + master + pad1))
    memcpy(&MD5Context, &pSecure->HandshakeMD5, sizeof(MD5Context));
    CryptMD5Update(&MD5Context, "CLNT", 4);
    CryptMD5Update(&MD5Context, pSecure->MasterKey, sizeof(pSecure->MasterKey));
    CryptMD5Update(&MD5Context, _SSL3_Pad1, SSL3_PAD_MD5);
    CryptMD5Final(&MD5Context, MacTemp, SSL3_MAC_MD5);
    CryptMD5Init(&MD5Context);
    CryptMD5Update(&MD5Context, pSecure->MasterKey, sizeof(pSecure->MasterKey));
    CryptMD5Update(&MD5Context, _SSL3_Pad2, SSL3_PAD_MD5);
    CryptMD5Update(&MD5Context, MacTemp, SSL3_MAC_MD5);
    CryptMD5Final(&MD5Context, strBody, SSL3_MAC_MD5);

    // sha(master + pad2 + sha(handshake + sender + master + pad1))
    memcpy(&SHAContext, &pSecure->HandshakeSHA, sizeof(SHAContext));
    CryptSha1Update(&SHAContext, (const unsigned char *)"CLNT", 4);
    CryptSha1Update(&SHAContext, pSecure->MasterKey, sizeof(pSecure->MasterKey));
    CryptSha1Update(&SHAContext, _SSL3_Pad1, SSL3_PAD_SHA);
    CryptSha1Final(&SHAContext, MacTemp, SSL3_MAC_SHA);
    CryptSha1Init(&SHAContext);
    CryptSha1Update(&SHAContext, pSecure->MasterKey, sizeof(pSecure->MasterKey));
    CryptSha1Update(&SHAContext, _SSL3_Pad2, SSL3_PAD_SHA);
    CryptSha1Update(&SHAContext, MacTemp, SSL3_MAC_SHA);
    CryptSha1Final(&SHAContext, strBody+SSL3_MAC_MD5, SSL3_MAC_SHA);

    // setup the header
    strHead[0] = SSL3_MSG_FINISHED;
    strHead[1] = 0;
    strHead[2] = 0;
    strHead[3] = SSL3_MAC_MD5+SSL3_MAC_SHA;

    // send the finish message
    _SendPacket(pState, SSL3_REC_HANDSHAKE, strHead, sizeof(strHead), strBody, SSL3_MAC_MD5+SSL3_MAC_SHA);
    return(ST3_RECV_CHANGE);
}

/**
  \brief Process the server's ChangeCipherSpec: start decrypting with the server key.
  \param pState  Module state.
  \param pData   Record data.
  \return        The next state (ST3_RECV_FINISH).
*/
// 0x83213EA0
static int _ProtoSSLUpdateRecvChange(ProtoSSLRefT *pState, const unsigned char *pData)
{
    SecureStateT *pSecure = pState->pSecure;

    // set up the read cipher
    CryptArc4Init(&pSecure->ReadArc4, pSecure->pServerKey, SSL3_KEYLEN_128, 1);

    // the first encrypted record has sequence number zero
    pSecure->uRecvSeqn = 0;
    return(ST3_RECV_FINISH);
}

/**
  \brief Process the server Finished message: compare it with the hashes of the handshake with
         the "SRVR" sender (dumps both on a mismatch).
  \param pState  Module state.
  \param pData   Message body.
  \return        The next state (ST3_SECURE), or ST_FAIL_SECURE.
*/
// 0x83213F10
static int _ProtoSSLUpdateRecvServerFinish(ProtoSSLRefT *pState, const unsigned char *pData)
{
    CryptMD5T MD5Context;
    CryptSha1T SHAContext;
    unsigned char MacTemp[20];
    unsigned char strMD5[16];
    unsigned char strSHA[20];
    SecureStateT *pSecure = pState->pSecure;

    // md5(master + pad2 + md5(handshake + sender + master + pad1))
    memcpy(&MD5Context, &pSecure->HandshakeMD5, sizeof(MD5Context));
    CryptMD5Update(&MD5Context, "SRVR", 4);
    CryptMD5Update(&MD5Context, pSecure->MasterKey, sizeof(pSecure->MasterKey));
    CryptMD5Update(&MD5Context, _SSL3_Pad1, SSL3_PAD_MD5);
    CryptMD5Final(&MD5Context, MacTemp, SSL3_MAC_MD5);
    CryptMD5Init(&MD5Context);
    CryptMD5Update(&MD5Context, pSecure->MasterKey, sizeof(pSecure->MasterKey));
    CryptMD5Update(&MD5Context, _SSL3_Pad2, SSL3_PAD_MD5);
    CryptMD5Update(&MD5Context, MacTemp, SSL3_MAC_MD5);
    CryptMD5Final(&MD5Context, strMD5, SSL3_MAC_MD5);

    // sha(master + pad2 + sha(handshake + sender + master + pad1))
    memcpy(&SHAContext, &pSecure->HandshakeSHA, sizeof(SHAContext));
    CryptSha1Update(&SHAContext, (const unsigned char *)"SRVR", 4);
    CryptSha1Update(&SHAContext, pSecure->MasterKey, sizeof(pSecure->MasterKey));
    CryptSha1Update(&SHAContext, _SSL3_Pad1, SSL3_PAD_SHA);
    CryptSha1Final(&SHAContext, MacTemp, SSL3_MAC_SHA);
    CryptSha1Init(&SHAContext);
    CryptSha1Update(&SHAContext, pSecure->MasterKey, sizeof(pSecure->MasterKey));
    CryptSha1Update(&SHAContext, _SSL3_Pad2, SSL3_PAD_SHA);
    CryptSha1Update(&SHAContext, MacTemp, SSL3_MAC_SHA);
    CryptSha1Final(&SHAContext, strSHA, SSL3_MAC_SHA);

    // compare with the received hashes
    if ((memcmp(strMD5, pData, SSL3_MAC_MD5) != 0) || (memcmp(strSHA, pData+SSL3_MAC_MD5, SSL3_MAC_SHA) != 0))
    {
        NetPrintMemCode(strMD5, SSL3_MAC_MD5, "Server Final MD5 Calc");
        NetPrintMemCode(pData, SSL3_MAC_MD5, "Server Final MD5 Recv");
        NetPrintMemCode(strSHA, SSL3_MAC_SHA, "Server Final SHA Calc");
        NetPrintMemCode(pData+SSL3_MAC_MD5, SSL3_MAC_SHA, "Server Final SHA Recv");
        return(ST_FAIL_SECURE);
    }
    return(ST3_SECURE);
}

/*** Public Functions: update, send, receive, status ******************************************/

/**
  \brief Drive the connection: finish the host lookup and the connect, then run the SSL3 handshake
         and the secure record send and receive until no data moves.
  \param pState  Module state.
*/
// 0x83210D40
void ProtoSSLUpdate(ProtoSSLRefT *pState)
{
    int iXfer;
    int iResult;
    const unsigned char *pData;
    SecureStateT *pSecure = pState->pSecure;

    // resolve the address
    if ((pState->iState == ST_ADDR) && (pState->pHost->Done(pState->pHost) != 0))
    {
        if (pState->pHost->addr == 0)
        {
            pState->iState = ST_FAIL_DNS;
        }
        else
        {
            pState->iState = ST_CONN;
            SockaddrInSetAddr(&pState->PeerAddr, pState->pHost->addr);
        }

        // done with resolver record
        pState->pHost->Free(pState->pHost);
        pState->pHost = NULL;
    }

    // start the connect
    if (pState->iState == ST_CONN)
    {
        SocketConnect(pState->pSock, &pState->PeerAddr, sizeof(pState->PeerAddr));
        pState->iState = ST_WAIT_CONN;
    }

    // wait for the connect to complete
    if (pState->iState == ST_WAIT_CONN)
    {
        iResult = SocketInfo(pState->pSock, 'stat', 0, NULL, 0);
        if (iResult > 0)
        {
            pState->iState = (pSecure != NULL) ? ST3_SEND_HELLO : ST_UNSECURE;
            pState->iClosed = 0;
        }
        if (iResult < 0)
        {
            pState->iState = ST_FAIL_CONN;
            pState->iClosed = 1;
        }
    }

    // handle secure i/o (plain i/o goes straight to the socket in ProtoSSLSend/ProtoSSLRecv)
    while ((pState->pSock != NULL) && (pState->iState >= ST3_SEND_HELLO) && (pState->iState <= ST3_SECURE))
    {
        iXfer = 0;

        // run the send steps of the handshake once the previous record is out
        if (pSecure->iSendProg == pSecure->iSendSize)
        {
            if (pState->iState == ST3_SEND_HELLO)
            {
                pState->iState = _ProtoSSLUpdateSendClientHello(pState);
            }
            else if (pState->iState == ST3_SEND_KEY)
            {
                pState->iState = _ProtoSSLUpdateSendClientKey(pState);
            }
            else if (pState->iState == ST3_SEND_CHANGE)
            {
                pState->iState = _ProtoSSLUpdateSendChange(pState);
            }
            else if (pState->iState == ST3_SEND_FINISH)
            {
                pState->iState = _ProtoSSLUpdateSendClientFinish(pState);
            }
        }

        // send any pending record data
        if (pSecure->iSendProg < pSecure->iSendSize)
        {
            iResult = SocketSendto(pState->pSock, (const char *)pSecure->SendData+pSecure->iSendProg, pSecure->iSendSize-pSecure->iSendProg, 0, NULL, 0);
            if (iResult > 0)
            {
                pSecure->iSendProg += iResult;
                iXfer = 1;
            }
            // see if the record is sent
            if (pSecure->iSendProg == pSecure->iSendSize)
            {
                pSecure->iSendSize = 0;
                pSecure->iSendProg = 0;
            }
        }

        // receive the record header
        if (pSecure->iRecvSize < SSL_MIN_PACKET)
        {
            iResult = SocketRecvfrom(pState->pSock, (char *)pSecure->RecvData+pSecure->iRecvSize, SSL_MIN_PACKET-pSecure->iRecvSize, 0, NULL, 0);
            if (iResult > 0)
            {
                pSecure->iRecvSize += iResult;
                pSecure->iRecvProg = pSecure->iRecvSize;
            }
            if (iResult < 0)
            {
                pState->iClosed = 1;
            }
        }

        // with the header in, add the record length (zero for a wrong version)
        if (pSecure->iRecvSize == SSL_MIN_PACKET)
        {
            if ((pSecure->RecvData[1] != SSL3_VERSION_MAJOR) || (pSecure->RecvData[2] != SSL3_VERSION_MINOR))
            {
                pSecure->RecvData[3] = 0;
                pSecure->RecvData[4] = 0;
            }
            pSecure->iRecvSize += (pSecure->RecvData[3]<<8)|(pSecure->RecvData[4]<<0);
        }

        // receive the record data
        if (pSecure->iRecvProg < pSecure->iRecvSize)
        {
            iResult = SocketRecvfrom(pState->pSock, (char *)pSecure->RecvData+pSecure->iRecvProg, pSecure->iRecvSize-pSecure->iRecvProg, 0, NULL, 0);
            if (iResult > 0)
            {
                pSecure->iRecvProg += iResult;
                iXfer = 1;
                // process the record once complete
                if (pSecure->iRecvProg == pSecure->iRecvSize)
                {
                    _RecvPacket(pState);
                }
            }
            if (iResult < 0)
            {
                pState->iClosed = 1;
                if (DEBUG_ENC_PERF)
                {
                    NetPrintfCode("protossl: SSL Perf: closed %dms\n", NetTick()-pState->pSecure->uTimer);
                    pState->pSecure->uTimer = 0;
                }
            }
        }

        // process a complete record
        if ((pSecure->iRecvProg == pSecure->iRecvSize) && (pSecure->iRecvBase < pSecure->iRecvSize))
        {
            if (pSecure->RecvData[0] == SSL3_REC_ALERT)
            {
                // a close notify closes the connection, any other alert fails it
                if ((pSecure->RecvData[5] == SSL3_ALERT_LEVEL_WARNING) && (pSecure->RecvData[6] == SSL3_ALERT_DESC_CLOSE_NOTIFY))
                {
                    pState->iClosed = 1;
                    pSecure->iRecvBase = 0;
                    pSecure->iRecvSize = 0;
                    pSecure->iRecvProg = 0;
                    if (DEBUG_ENC_PERF)
                    {
                        NetPrintfCode("protossl: SSL Perf: closed %dms\n", NetTick()-pState->pSecure->uTimer);
                        pState->pSecure->uTimer = 0;
                    }
                }
                else
                {
                    NetPrintfCode("protossl: ALERT: level=%d, type=%d\n", pSecure->RecvData[5], pSecure->RecvData[6]);
                    pState->iState = ST_FAIL_SECURE;
                }
            }
            else if (pState->iState == ST3_RECV_HELLO)
            {
                // the server's hello, certificate, key exchange and hello done
                if ((pData = (const unsigned char *)_RecvHandshake(pState, SSL3_MSG_SERVER_HELLO)) != NULL)
                {
                    pState->iState = _ProtoSSLUpdateRecvServerHello(pState, pData);
                }
                else if ((pData = (const unsigned char *)_RecvHandshake(pState, SSL3_MSG_CERTIFICATE)) != NULL)
                {
                    pState->iState = _ProtoSSLUpdateRecvServerCert(pState, pData);
                }
                else if ((pData = (const unsigned char *)_RecvHandshake(pState, SSL3_MSG_SERVER_KEY)) != NULL)
                {
                    pState->iState = _ProtoSSLUpdateRecvServerKey(pState, pData);
                }
                else if ((pData = (const unsigned char *)_RecvHandshake(pState, SSL3_MSG_CERT_REQ)) != NULL)
                {
                    pState->iState = ST_FAIL_SECURE;
                    NetPrintfCode("protossl: server wants our cert\n");
                }
                else if ((pData = (const unsigned char *)_RecvHandshake(pState, SSL3_MSG_SERVER_DONE)) != NULL)
                {
                    pState->iState = _ProtoSSLUpdateRecvServerDone(pState, pData);
                }
            }
            else if (pState->iState == ST3_RECV_CHANGE)
            {
                // the server's change cipher spec record
                if (pSecure->RecvData[0] == SSL3_REC_CIPHER)
                {
                    pState->iState = _ProtoSSLUpdateRecvChange(pState, pSecure->RecvData+pSecure->iRecvBase);
                    pSecure->iRecvBase = pSecure->iRecvSize;
                }
            }
            else if (pState->iState == ST3_RECV_FINISH)
            {
                // the server's finished message
                if ((pData = (const unsigned char *)_RecvHandshake(pState, SSL3_MSG_FINISHED)) != NULL)
                {
                    pState->iState = _ProtoSSLUpdateRecvServerFinish(pState, pData);
                }
            }

            // empty the buffer once the record is consumed
            if (pSecure->iRecvBase >= pSecure->iRecvSize)
            {
                pSecure->iRecvBase = 0;
                pSecure->iRecvSize = 0;
                pSecure->iRecvProg = 0;
            }
        }

        // stop once no data moves
        if (iXfer == 0)
        {
            break;
        }
    }
}

/**
  \brief Send application data (one record per call on a secure connection).
  \param pState   Module state.
  \param pBuffer  Data to send.
  \param iLength  Size of the data (negative: a string, its length).
  \return         Bytes accepted (zero if the previous record is still being sent), or a negative
                  SOCKERR_* error.
*/
// 0x83214170
int ProtoSSLSend(ProtoSSLRefT *pState, const char *pBuffer, int iLength)
{
    int iResult = SOCKERR_CLOSED;
    SecureStateT *pSecure = pState->pSecure;

    // allow easy string sends
    if (iLength < 0)
    {
        iLength = (int)strlen(pBuffer);
    }

    // make sure we are connected
    if (pState->iState == ST3_SECURE)
    {
        iResult = 0;
        // only send when the previous record is out
        if (pSecure->iSendSize == 0)
        {
            // limit the record size
            if (iLength > SSL_SNDLIM_PACKET)
            {
                iLength = SSL_SNDLIM_PACKET;
            }

            // setup packet for send
            _SendPacket(pState, SSL3_REC_APPLICATION, NULL, 0, pBuffer, iLength);
            iResult = iLength;

            // try to send now
            ProtoSSLUpdate(pState);
        }
    }

    // handle plain send
    if (pState->iState == ST_UNSECURE)
    {
        iResult = SocketSendto(pState->pSock, pBuffer, iLength, 0, NULL, 0);
    }
    return(iResult);
}

/**
  \brief Receive application data (a secure connection delivers one record at a time).
  \param pState   Module state.
  \param pBuffer  Output buffer (terminated when there is room).
  \param iLength  Size of the buffer.
  \return         Bytes received, zero if none, or a negative SOCKERR_* error.
*/
// 0x83214280
int ProtoSSLRecv(ProtoSSLRefT *pState, char *pBuffer, int iLength)
{
    int iResult = SOCKERR_CLOSED;
    SecureStateT *pSecure = pState->pSecure;

    // make sure we are connected
    if (pState->iState == ST3_SECURE)
    {
        iResult = 0;

        // receive more data if a record is incomplete
        if (pSecure->iRecvProg != pSecure->iRecvSize)
        {
            ProtoSSLUpdate(pState);
        }

        // a closed connection with an incomplete record is done
        if (((pSecure->iRecvSize < SSL_MIN_PACKET) || (pSecure->iRecvProg < pSecure->iRecvSize)) && (pState->iClosed != 0))
        {
            iResult = SOCKERR_CLOSED;
        }
        // copy out the data of a complete application record
        else if ((pSecure->iRecvProg == pSecure->iRecvSize) && (pSecure->iRecvBase < pSecure->iRecvSize) && (pSecure->RecvData[0] == SSL3_REC_APPLICATION))
        {
            iResult = pSecure->iRecvSize-pSecure->iRecvBase;
            if (iResult > iLength)
            {
                iResult = iLength;
            }
            memcpy(pBuffer, pSecure->RecvData+pSecure->iRecvBase, iResult);
            pSecure->iRecvBase += iResult;

            // empty the buffer once the record is consumed
            if (pSecure->iRecvBase >= pSecure->iRecvSize)
            {
                pSecure->iRecvBase = 0;
                pSecure->iRecvSize = 0;
                pSecure->iRecvProg = 0;
            }
        }
    }

    // handle plain receive
    if (pState->iState == ST_UNSECURE)
    {
        iResult = SocketRecvfrom(pState->pSock, pBuffer, iLength, 0, NULL, 0);
    }

    // terminate the data if there is room
    if ((iResult > 0) && (iResult < iLength))
    {
        pBuffer[iResult] = 0;
    }
    return(iResult);
}

/**
  \brief Get module status: 'sock' copies out the socket pointer; anything else is passed to
         SocketInfo, with 'stat' adjusted to the connection state (negative after a failure,
         zero until connected and the handshake is done).
  \param pState   Module state.
  \param iSelect  Status selector.
  \param pBuffer  Output buffer.
  \param iLength  Size of pBuffer.
  \return         Selector-specific result, -1 on error.
*/
// 0x83214498
int ProtoSSLStat(ProtoSSLRefT *pState, int iSelect, void *pBuffer, int iLength)
{
    int iResult = -1;

    // pass back the socket
    if (iSelect == 'sock')
    {
        if ((pBuffer == NULL) || (iLength != sizeof(pState->pSock)))
        {
            return(-1);
        }
        memcpy(pBuffer, &pState->pSock, sizeof(pState->pSock));
        return(0);
    }

    // pass through to the socket
    if (pState->pSock != NULL)
    {
        iResult = SocketInfo(pState->pSock, iSelect, 0, pBuffer, iLength);

        // adjust the connection status
        if (iSelect == 'stat')
        {
            // a failed connection is closed
            if (pState->iState >= ST_FAIL)
            {
                iResult = -1;
            }
            // not connected while resolving the address
            if (pState->iState == ST_ADDR)
            {
                iResult = 0;
            }
            // not connected until the handshake is done
            if ((iResult > 0) && (pState->iState != ST_UNSECURE) && (pState->iState != ST3_SECURE))
            {
                iResult = 0;
            }
        }
    }
    return(iResult);
}
