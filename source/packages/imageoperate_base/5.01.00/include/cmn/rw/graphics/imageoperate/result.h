// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The RW_SUCCEEDED / RW_FAILED tests of the int result codes used by rw::graphics::imageoperate.

#ifndef RW_GRAPHICS_IMAGEOPERATE_RESULT_H
#define RW_GRAPHICS_IMAGEOPERATE_RESULT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace graphics {
namespace imageoperate {

/// Results of the filters besides 0 (success) and -1 (a bad argument), shared by all of them. The
/// names are reconstructions (the game keeps only the values); they are defined here once because
/// the filters were compiled together as one unity build (BB_runtime.imageoperatebase).
enum
{
    kResultNoSourceImage = -3000,       ///< The input image is not valid.
    kResultNoDestinationImage = -3010,  ///< The output image is not valid.
    kResultUnsupportedFormat = -3020,   ///< The image's format is not supported.
    kResultBadOutputImage = -3030,      ///< The output image does not fit the result.
    kResultBadParameter = -3040         ///< A filter setting is not supported.
};

/**
  \brief Tests a result code for success.
  \param result  Result code (zero or positive on success).
  \return        true when result is not negative.
*/
// 0x8340BBE0
inline bool RW_SUCCEEDED(const int &result)
{
    return result >= 0;
}

/**
  \brief Tests a result code for failure.
  \param result  Result code (negative on failure).
  \return        true when result is negative.
*/
// 0x82EE5598
inline bool RW_FAILED(const int &result)
{
    return result < 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_RESULT_H
