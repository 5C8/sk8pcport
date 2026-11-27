// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptExtObject's helpers for extension objects (game-side ActionScript classes): reading the
/// call's parameters, making objects and functions, reading and setting script variables;
/// included by AptExtObject.cpp.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (Skate It's
/// AptExtObject.inl gives the file and the order, the Apt 3.02.02 AptExtObject.cpp, where these
/// moved later, the bodies; that version also takes an AptUpdateAutoLock in each). The library was
/// built with these members out of line (APT_INLINE empty), so they are plain functions here; the
/// assert sits on the line the binary passes (#line).
///
/// The extension functions run inside the action interpreter (gAptActionInterpreter): their
/// parameters are on its stack, and variables are looked up and set through it.

////////////////////////////////////////////////////////////////////////////////////////////////////
// Parameters
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Gets a parameter of the extension function being called.

  The parameters are on the action interpreter's stack.

  \param iParam  Index of the parameter (0 for the first).
  \return        The parameter, or NULL when it is undefined.
*/
// 0x839FD6E8
AptValue *AptExtObject::GetParam(const int iParam)
{
#line 59
    APT_ASSERT(iParam >= 0);

    AptValue *pValue = gAptActionInterpreter.stackAt(iParam);
    if (pValue && pValue->getIsDefined())
    {
        return pValue;
    }
    return NULL;
}

/// \return  The shared undefined value (gpUndefinedValue).
// 0x839E9B48
AptValue *AptExtObject::GetUndefinedValue()
{
    return gpUndefinedValue;
}

/**
  \brief Makes an empty script object with the default hash table size (AptObject's, 8).
  \return  The new AptObject (garbage collected).
*/
// 0x83A19910
AptValue *AptExtObject::CreateNewAptObject()
{
    return new AptObject(AptVFT_Object);
}

/**
  \brief Makes an empty script object.
  \param iHashSize  The initial size of its member hash table.
  \return           The new AptObject (garbage collected).
*/
// 0x83A19968
AptValue *AptExtObject::CreateNewAptObject(const int iHashSize)
{
    return new AptObject(AptVFT_Object, iHashSize);
}

/**
  \brief Makes a native function object calling a C++ function; used by the extension objects
  to register their functions.
  \param pAptExtFnc  The C++ function (an AptNativeFunction callback).
  \return            The new AptNativeFunction (garbage collected).
*/
// 0x83A199D0
AptNativeFunction *AptExtObject::CreateNewAptFunction(void *pAptExtFnc)
{
    return new AptNativeFunction((AptValue *(*)(AptValue *, int))pAptExtFnc);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Variables
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Looks up a script variable.
  \param pContext   The scope to look the variable up in.
  \param pVariable  The variable's name.
  \return           The variable's value, or NULL when it is not found or undefined.
*/
// 0x83A39650
AptValue *AptExtObject::GetVariable(AptValue *pContext, const EAStringC *const pVariable)
{
    // Default flags (the binary passes them): bGlobal 1, bLookInFunctionScope 1, bIsMember 0.
    AptValue *pValue = gAptActionInterpreter.getVariable(pContext, NULL, pVariable);
    if (pValue && pValue->getIsDefined())
    {
        return pValue;
    }
    return NULL;
}

/**
  \brief Sets a script variable.
  \param pContext  The scope to set the variable in.
  \param pName     The variable's name.
  \param pValue    The new value.
  \return          Whether the variable was set.
*/
// 0x83A396B0
bool AptExtObject::SetVariable(AptValue *pContext, const EAStringC *const pName, AptValue *const pValue)
{
    // Default flags (the binary passes them): bGlobal 1, bLookInFunctionScope 1, bIsMember 0.
    return gAptActionInterpreter.setVariable(pContext, NULL, pName, pValue);
}
