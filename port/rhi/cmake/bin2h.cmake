# cmake -DINPUT=<file> -DOUTPUT=<header> -DSYMBOL=<name> -P bin2h.cmake
# Writes a binary file as a C array: `alignas(4) const unsigned char <name>[]`
# plus `const unsigned int <name>_size`. A missing or empty input yields an
# empty array of size 0 (a shader flavour that was not built).

set(_hex "")
if(EXISTS "${INPUT}")
  file(READ "${INPUT}" _hex HEX)
endif()
string(LENGTH "${_hex}" _hex_length)
math(EXPR _size "${_hex_length} / 2")
if(_size EQUAL 0)
  set(_body "0")
else()
  string(REGEX REPLACE "(................................)" "\\1\n" _hex "${_hex}")
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _body "${_hex}")
endif()
file(WRITE "${OUTPUT}"
"// Generated from ${INPUT} by bin2h.cmake. Do not edit.
alignas(4) static const unsigned char ${SYMBOL}[] = {
${_body}
};
static const unsigned int ${SYMBOL}_size = ${_size};
")
