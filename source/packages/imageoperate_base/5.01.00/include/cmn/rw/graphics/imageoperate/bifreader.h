// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Text helpers of the BIF image reader (bifreader.cpp): digit test, reading of a (quoted, escaped)
/// string token, and parsing of integers in a given radix or with a radix prefix.

#ifndef RW_GRAPHICS_IMAGEOPERATE_BIFREADER_H
#define RW_GRAPHICS_IMAGEOPERATE_BIFREADER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace graphics {
namespace imageoperate {

int BIFisdigit(int c);

char *BIFgetstring(char *buf, char *s);

int BIFatoiradix(char *s, int Radix);

int BIFatoi(char *s);

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_BIFREADER_H
