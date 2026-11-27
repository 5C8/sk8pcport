// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::Trc: a TRC message (localized text) with up to four localized answer options.
/// The library shipped without debug info: rebuilt from the binary (layout, names of statics and locals are
/// reconstructions; parameter names from the Skate 2 PDB).

#include "realmemcard_core/trc.h"
#include "realmemcard_core/locale.h"

namespace RealmcCore {

/** \brief An empty option (message id 0, no text). */
// 0x83A52110
Trc::Option::Option() : msgId(0)
{
}

/** \brief Copies an option. */
// 0x83A52AB8
Trc::Option::Option(const Option &other) : msgId(other.msgId), msg(other.msg)
{
}

/** \brief Copies a TRC message: id, text and every option slot. */
// 0x83A52AF8
Trc::Trc(const Trc &other) : msgId(other.msgId), msg(other.msg), numOptions(other.numOptions)
{
    // Each slot copied by hand (the binary has the four copies one after another, not a loop).
    options[0].msgId = other.options[0].msgId;
    options[0].msg = other.options[0].msg;
    options[1].msgId = other.options[1].msgId;
    options[1].msg = other.options[1].msg;
    options[2].msgId = other.options[2].msgId;
    options[2].msg = other.options[2].msg;
    options[3].msgId = other.options[3].msgId;
    options[3].msg = other.options[3].msg;
}

/**
  \brief A TRC message whose text takes no arguments.
  \param _msgId    Localized string id of the message.
  \param _options  Option string ids, one per byte (PackMsgOptions).
*/
// 0x83A532D8
Trc::Trc(int _msgId, int _options) : msgId(_msgId), msg(Locale::GetString(_msgId, NULL))
{
    _SetMsgOptions(_options);
}

/**
  \brief A TRC message whose text formats one string.
  \param _msgId    Localized string id of the message.
  \param _options  Option string ids, one per byte (PackMsgOptions).
  \param msgstr    String argument of the text.
*/
// 0x83A533B8
Trc::Trc(int _msgId, int _options, const eastl::basic_string<wchar_t,allocator> &msgstr)
    : msgId(_msgId), msg(Locale::GetString(_msgId, "s", msgstr.c_str()))
{
    _SetMsgOptions(_options);
}

/**
  \brief A TRC message whose text formats one integer.
  \param _msgId    Localized string id of the message.
  \param _options  Option string ids, one per byte (PackMsgOptions).
  \param msgnum    Integer argument of the text.
*/
// 0x83A53498
Trc::Trc(int _msgId, int _options, int msgnum) : msgId(_msgId), msg(Locale::GetString(_msgId, "d", msgnum))
{
    _SetMsgOptions(_options);
}

/**
  \brief A TRC message whose text formats a string and an integer.
  \param _msgId    Localized string id of the message.
  \param _options  Option string ids, one per byte (PackMsgOptions).
  \param msgstr    String argument of the text.
  \param msgnum    Integer argument of the text.
*/
// 0x83A53578
Trc::Trc(int _msgId, int _options, const eastl::basic_string<wchar_t,allocator> &msgstr, int msgnum)
    : msgId(_msgId), msg(Locale::GetString(_msgId, "sd", msgstr.c_str(), msgnum))
{
    _SetMsgOptions(_options);
}

/**
  \brief A TRC message whose text formats two strings.
  \param _msgId    Localized string id of the message.
  \param _options  Option string ids, one per byte (PackMsgOptions).
  \param msgstr    First string argument of the text.
  \param msgstr2   Second string argument of the text.
*/
// 0x83A53660
Trc::Trc(int _msgId, int _options, const eastl::basic_string<wchar_t,allocator> &msgstr,
         const eastl::basic_string<wchar_t,allocator> &msgstr2)
    : msgId(_msgId), msg(Locale::GetString(_msgId, "ss", msgstr.c_str(), msgstr2.c_str()))
{
    _SetMsgOptions(_options);
}

/**
  \brief Fills the options from packed string ids, lowest byte first, until no ids are left.
  \param _options  Option string ids, one per byte (PackMsgOptions); a zero byte above a non-zero one still
                   adds an option.
*/
// 0x83A52C48
void Trc::_SetMsgOptions(int _options)
{
    numOptions = 0;
    while (_options != 0)
    {
        const int index = numOptions++;
        options[index].msgId = _options & 0xFF;
        options[index].msg = Locale::GetString(_options & 0xFF, NULL);
        _options >>= 8;
    }
}

} // namespace RealmcCore
