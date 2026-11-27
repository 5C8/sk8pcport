// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValue.inl: AptValue's checked casts to the concrete value types: each asserts that the value
/// has the type, then returns it as that type.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the Apt 3.02.02
/// AptValue.inl is the model). APT_INLINE is empty in Apt 2.03, so these are ordinary out-of-line
/// functions; AptValue.cpp includes this file (the binary's copies carry this file's __FILE__, and
/// they come first in AptValue.cpp's code). Each assert sits on the line the binary passes (#line).
/// The casts of the types Apt 2.03 compiles out (Sound, Mouse, Global, ScriptColour, LoadVars) are
/// not in the binary and are not written here; c_string is in AptValue.cpp.
///
/// The value types derive from AptValue without adjusting the pointer, so each cast is a plain
/// pointer conversion of this.

/**
  \brief The value as a lookup (a cached member-name lookup) (asserts it is one).
  \return  The value.
*/
// 0x839E8D20
AptLookup *AptValue::c_lookup() const
{
#line 60
    APT_ASSERT(isLookup());
    return (AptLookup *)this;
}

/**
  \brief The value as an integer (asserts it is one).
  \return  The value.
*/
// 0x839E8D80
AptInteger *AptValue::c_integer() const
{
#line 85
    APT_ASSERT(isInteger());
    return (AptInteger *)this;
}

/**
  \brief The value as a register reference (asserts it is one).
  \return  The value.
*/
// 0x839E8DE0
AptRegister *AptValue::c_register() const
{
#line 110
    APT_ASSERT(isRegister());
    return (AptRegister *)this;
}

/**
  \brief The value as a float (asserts it is one).
  \return  The value.
*/
// 0x839E8E40
AptFloat *AptValue::c_float() const
{
#line 135
    APT_ASSERT(isFloat());
    return (AptFloat *)this;
}

/**
  \brief The value as a boolean (asserts it is one).
  \return  The value.
*/
// 0x839E8EA0
AptBoolean *AptValue::c_boolean() const
{
#line 160
    APT_ASSERT(isBoolean());
    return (AptBoolean *)this;
}

/**
  \brief The value as a script function (asserts it is one).
  \return  The value.
*/
// 0x839E8F00
AptScriptFunctionBase *AptValue::c_scriptfunction() const
{
#line 185
    APT_ASSERT(isScriptFunction());
    return (AptScriptFunctionBase *)this;
}

/**
  \brief The value as a native function (asserts it is one).
  \return  The value.
*/
// 0x839E8F60
AptNativeFunction *AptValue::c_nativefunction() const
{
#line 210
    APT_ASSERT(isNativeFunction());
    return (AptNativeFunction *)this;
}

/**
  \brief The value as a character instance handle (asserts it is one).
  \param bUndefOK  Whether an undefined handle is accepted too.
  \return  The value.
*/
// 0x839E8FC0
AptCIH *AptValue::c_cih(bool bUndefOK) const
{
#line 234
    APT_ASSERT(isCIH(bUndefOK));
    return (AptCIH *)this;
}

/**
  \brief The value as an array (asserts it is one).
  \return  The value.
*/
// 0x839E9020
AptArray *AptValue::c_array() const
{
#line 259
    APT_ASSERT(isArray());
    return (AptArray *)this;
}

/**
  \brief The value as a Key object (asserts it is one).
  \return  The value.
*/
// 0x839E9080
AptKey *AptValue::c_key() const
{
#line 311
    APT_ASSERT(isKey());
    return (AptKey *)this;
}

/**
  \brief The value as a Math object (asserts it is one).
  \return  The value.
*/
// 0x839E90E0
AptMathObj *AptValue::c_math() const
{
#line 389
    APT_ASSERT(isMath());
    return (AptMathObj *)this;
}

/**
  \brief The value as an object (asserts it is one).
  \return  The value.
*/
// 0x839E9140
AptObject *AptValue::c_object() const
{
#line 442
    APT_ASSERT(isObject());
    return (AptObject *)this;
}

/**
  \brief The value as a prototype (asserts it is one).
  \return  The value.
*/
// 0x839E91A0
AptPrototype *AptValue::c_prototype() const
{
#line 467
    APT_ASSERT(isPrototype());
    return (AptPrototype *)this;
}

/**
  \brief The value as a Date object (asserts it is one).
  \return  The value.
*/
// 0x839E9200
AptDate *AptValue::c_date() const
{
#line 492
    APT_ASSERT(isDate());
    return (AptDate *)this;
}

/**
  \brief The value as a TextFormat object (asserts it is one).
  \return  The value.
*/
// 0x839E9260
AptTextFormat *AptValue::c_textformat() const
{
#line 517
    APT_ASSERT(isTextFormat());
    return (AptTextFormat *)this;
}

/**
  \brief The value as a MovieClip object (asserts it is one).
  \return  The value.
*/
// 0x839E92C0
AptMovieClip *AptValue::c_movieClip() const
{
#line 542
    APT_ASSERT(isMovieClip());
    return (AptMovieClip *)this;
}

/**
  \brief The value as a XML node (asserts it is one).
  \return  The value.
*/
// 0x839E9320
AptXmlNode *AptValue::c_xmlnode() const
{
#line 567
    APT_ASSERT(isXmlNode());
    return (AptXmlNode *)this;
}

/**
  \brief The value as a XML document (asserts it is one).
  \return  The value.
*/
// 0x839E93B0
AptXml *AptValue::c_xml() const
{
#line 592
    APT_ASSERT(isXml());
    return (AptXml *)this;
}

/**
  \brief The value as a XML attribute list (asserts it is one).
  \return  The value.
*/
// 0x839E9440
AptXmlAttributes *AptValue::c_xmlattributes() const
{
#line 617
    APT_ASSERT(isXmlAttributes());
    return (AptXmlAttributes *)this;
}

/**
  \brief The value as a Stage object (asserts it is one).
  \return  The value.
*/
// 0x839E94D0
AptStage *AptValue::c_stage() const
{
#line 671
    APT_ASSERT(isStage());
    return (AptStage *)this;
}
