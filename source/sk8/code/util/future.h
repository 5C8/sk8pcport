// (c) Electronic Arts. All Rights Reserved.

/// \file
/// future: a result that another job fills in later, with a ready flag.

#ifndef UTIL_FUTURE_H
#define UTIL_FUTURE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

/**
  \brief Holds a result of type T that is produced asynchronously (the physics prediction job fills
         future<Sk8::Physics::PredictionResults,1>): the producer writes the result and sets the
         ready flag, the consumer checks IsReady before reading GetResult.
*/
template <typename T, int N>
class future
{
    typedef future<T,N> tfuture;
    typedef T tfuture_Result;

    T mFutureResult;
    volatile bool mIsReady;

public:
    // (#line: the members sit on the lines of the original header, where GetResult's asserts
    // report them.)

    // 0x82995500: future<Sk8::Physics::PredictionResults,1>
#line 57
    future() : mIsReady(false) {}

    // 0x8296D120: future<Sk8::Physics::PredictionResults,1>
#line 62
    bool IsReady() const { return mIsReady; }

    // 0x82DD0A18: future<Sk8::Physics::PredictionResults,1>
#line 67
    const T &GetResult() const
    {
        XCORE_ASSERT_MSG(mIsReady, "Access to future Result while NOT ready.\n");
        return mFutureResult;
    }

    // 0x8296D130: future<Sk8::Physics::PredictionResults,1>
#line 72
    T &GetResult()
    {
        XCORE_ASSERT_MSG(mIsReady, "Access to future Result while NOT ready.\n");
        return mFutureResult;
    }

    /// The result without the ready check (for the producer).
    // 0x82D0DB28: future<Sk8::Physics::PredictionResults,1>
#line 82
    T &_GetResult() { return mFutureResult; }

    // 0x82D0DB30: future<Sk8::Physics::PredictionResults,1>
#line 101
    void SetReady(bool readystatus) { mIsReady = readystatus; }

    void SetResult(T &);
};

#endif // UTIL_FUTURE_H
