// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueFactory: creates Apt script values (string, integer, float, boolean, array, undefined).

#ifndef APTVALUEFACTORY_H
#define APTVALUEFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

class AptValue;

/// Creates the values of the Apt scripting layer: string (also printf-formatted), integer, float,
/// boolean, array and undefined.
class AptValueFactory
{
public:
    static AptValue *CreateString(const char *);

    static AptValue *CreateInteger(int);

    static AptValue *CreateFloat(float);

    static AptValue *CreateBoolean(bool);

    static AptValue *CreateArray(int, AptValue **);

    static AptValue *CreateStringFormatted(const char *, ...);

    static AptValue *CreateUndefined();
};

#endif // APTVALUEFACTORY_H
