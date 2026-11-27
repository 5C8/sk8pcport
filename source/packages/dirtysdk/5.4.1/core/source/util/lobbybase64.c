// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock LobbyBase64: Base-64 encoding and decoding (RFC alphabet, '=' padding).

#include "lobbybase64.h"

/*** Variables ********************************************************************************/

/*
   The table used in converting Base64 -> unsigned char.

   The table is designed such that after subtracting '+' from the base 64 value, the
   corresponding char value can be found by indexing into this table. Since the characters
   chosen by the Base64 designers are not contiguous in ASCII there are some holes in the table
   and these are filled with -1 to indicate an invalid value.
*/
static const char _LobbyBase64_strDecode[80] =
{
    62,                                                 // +
    -1, -1, -1,                                         // ,-.
    63,                                                 // /
    52, 53, 54, 55, 56, 57, 58, 59, 60, 61,             // 0-9
    -1, -1, -1, -1, -1, -1, -1,                         // :;<=>?@
    0,   1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, // A-
    13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, //  -Z
    -1, -1, -1, -1, -1, -1,                             // [\]^_`
    26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, // a-
    39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51  //  -z
};

/*** Public functions *************************************************************************/

/**
  \brief Base-64 encode a buffer: every 3 input bytes become 4 output characters, a final 1 or 2
         bytes are padded with '='; the output is NUL terminated.
  \param iInputLen  Length of the input.
  \param pInput     The input.
  \param pOutput    [out] The encoded string (4 characters per 3 input bytes, rounded up, plus
                    the terminator).
*/
// 0x83A62870
void LobbyBase64Encode(int iInputLen, const char *pInput, char *pOutput)
{
    int o = 0;
    int i = 0;
    const char *encode = _LobbyBase64_strEncode;

    // out0 is the top 6 bits of in0, out1 the bottom 2 bits of in0 with the top 4 bits of in1,
    // out2 the bottom 4 bits of in1 with the top 2 bits of in2, out3 the bottom 6 bits of in2
    while (iInputLen >= 3)
    {
        pOutput[o+0] = encode[(pInput[i]>>2)&0x3f];
        pOutput[o+1] = encode[((pInput[i]&0x3)<<4)|((pInput[i+1]>>4)&0x0f)];
        pOutput[o+2] = encode[((pInput[i+1]&0xf)<<2)|((pInput[i+2]>>6)&0x03)];
        pOutput[o+3] = encode[(pInput[i+2]&0x3f)];
        o += 4;
        i += 3;
        iInputLen -= 3;
    }

    // encode the remaining one or two bytes with padding
    switch (iInputLen)
    {
    case 1:
        pOutput[o+0] = encode[(pInput[i]>>2)&0x3f];
        pOutput[o+1] = encode[((pInput[i]&0x3)<<4)];
        pOutput[o+2] = '=';
        pOutput[o+3] = '=';
        o += 4;
        break;
    case 2:
        pOutput[o+0] = encode[(pInput[i]>>2)&0x3f];
        pOutput[o+1] = encode[((pInput[i]&0x3)<<4)|((pInput[i+1]>>4)&0x0f)];
        pOutput[o+2] = encode[((pInput[i+1]&0xf)<<2)];
        pOutput[o+3] = '=';
        o += 4;
        break;
    }

    pOutput[o] = '\0';
}

/**
  \brief Decode a Base-64 encoded string (the output is not NUL terminated).
  \param iInputLen  Length of the input (a multiple of 4).
  \param pInput     The encoded string.
  \param pOutput    [out] The decoded bytes (3 per 4 input characters).
  \return           1=success, 0=error (length not a multiple of 4, a character out of range or
                    not in the Base64 set in the first two places of a group). A padded group
                    returns whether it was the last one.
*/
// 0x83A62B98
int LobbyBase64Decode(int iInputLen, const char *pInput, char *pOutput)
{
    char ci0, ci1, ci2, ci3;
    char co0, co1, co2, co3;
    int o = 0;
    int i = 0;
    const char *decode = _LobbyBase64_strDecode;

    // the input must be a whole number of four-character groups
    if ((iInputLen % 4) != 0)
    {
        return(0);
    }

    while (iInputLen != 0)
    {
        ci0 = pInput[i];
        ci1 = pInput[i+1];
        ci2 = pInput[i+2];
        ci3 = pInput[i+3];

        // basic range validation
        if ((ci0 < '+') || (ci1 < '+') || (ci2 < '+') || (ci3 < '+') ||
            (ci0 > 'z') || (ci1 > 'z') || (ci2 > 'z') || (ci3 > 'z'))
        {
            return(0);
        }

        // decode the sequence
        co0 = decode[ci0-'+'];
        co1 = decode[ci1-'+'];
        co2 = decode[ci2-'+'];
        co3 = decode[ci3-'+'];
        iInputLen -= 4;

        if ((co0 >= 0) && (co1 >= 0))
        {
            if ((co2 >= 0) && (co3 >= 0))
            {
                pOutput[o+0] = (co0<<2)|((co1>>4)&0x3);
                pOutput[o+1] = (co1&0x3f)<<4|((co2>>2)&0x3F);
                pOutput[o+2] = ((co2&0x3)<<6)|co3;
                o += 3;
                i += 4;
            }
            else if ((ci2 == '=') && (ci3 == '='))
            {
                // one byte in the final group
                pOutput[o+0] = (co0<<2)|((co1>>4)&0x3);
                return(iInputLen == 0);
            }
            else if ((co2 >= 0) && (ci3 == '='))
            {
                // two bytes in the final group
                pOutput[o+0] = (co0<<2)|((co1>>4)&0x3);
                pOutput[o+1] = (co1&0x3f)<<4|((co2>>2)&0x3F);
                return(iInputLen == 0);
            }
            // any other invalid third or fourth character is not an error here: the loop goes
            // on without advancing i and o (the same group is read again until the length runs
            // out), and the result is success
        }
        else
        {
            // illegal input character
            return(0);
        }
    }

    return(1);
}
