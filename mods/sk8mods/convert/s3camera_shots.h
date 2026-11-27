// mods/sk8mods/convert/s3camera_shots.h - Skate 3 camera_shots vault rows -> Skate 1 Lua shot definitions.
//
// C++ port of mods/offboard/tools/data/graph_camera_shots.py (the reference: same text, byte for byte). Shared by
// the OffBoard data step (the off-board shots appended to Default_definitions.lua) and the High Cam mod (its high
// shots), so nothing here knows about either mod.
//
// Typical use:
//   s3vault::Names names;
//   for (const std::string& n : my_table_names) names.add(n);        // the caller's name table first (as load_db)
//   s3camera_shots::add_report_names(report_text, names);           // db.big data/db/skaterschema_summaryreport.txt
//   s3vault::Database db = ...;                                     // retail db.big (s3vault), with `names`
//   s3camera_shots::Rows rows = s3camera_shots::class_rows(db, "camera_shots");
//   s3camera_shots::Result r = s3camera_shots::write_shots(rows, {"drop_in", "runout"}, "OffBoard");
//   std::string lua = s3camera_shots::definitions_lua(skate1_default_definitions_bytes, r.group_text);
//
// Field mapping (see the Python docstring): angles are degrees in Skate 3 and radians in Skate 1 ("%.6f" of
// degrees * (pi / 180), as math.radians); other floats "%.2f"; COMWeight = ReferenceWeightCOM +
// ReferenceWeightDampedCOM (float32 values widened to double first); Anchor / CompassNorth above 2 become 0 except the
// modes the mods implement (OptionCompassNorth 6, OptionAnchor 5).
#pragma once
#include "sk8mods/convert/s3vault.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace s3camera_shots {

// A value as graph_camera_shots.dump_class_rows leaves it: a Python str (enums as hex, RefSpecs as "a,b,c",
// vectors / graphs as text), bool, float (float32 widened to double) or int; kNone = Python None (no bytes).
struct Value {
    enum Kind { kNone, kStr, kBool, kFloat, kInt } kind = kNone;
    std::string s;
    bool b = false;
    double f = 0;
    int64_t i = 0;
};
using Row = std::map<std::string, Value>;   // field name (or hex16 key) -> value; fields without a value are absent
using Rows = std::map<std::string, Row>;    // lower-case row name -> its fields (rows of one lower name merged)

// The names graph_camera_shots.load_db adds from the schema summary report (class names, then the parts of every
// "/....xml" line), in that order. Add the caller's own table before calling this.
void add_report_names(const std::string& report_text, s3vault::Names& names);

// class_rows(cname, db): every row of the class with each field resolved as vault.resolve_value does.
Rows class_rows(const s3vault::Database& db, const std::string& class_name);

struct Shot {
    std::string name;
    std::string status;            // "converted", "converted (lossy)", "no retail camera_shots row"
    bool written = false;
    std::vector<std::string> lossy;
    std::string lua;               // "    Shot{ name = ..., }"
    std::vector<std::string> blend;   // BlendShot1..3 row names ("" = none)
};
struct Result {
    std::vector<Shot> report;      // one per distinct requested / referenced name, first-seen order (rep dict)
    std::vector<std::string> done; // converted shots in output order
    std::string group_text;        // comment lines, Group( "<group>" ), the shots, EndGroup(); '\n' line ends
};

// write_shots: converts `names` plus the blend shots they reference (FIFO, case-insensitive dedup). `comment` is the
// two leading comment lines (default: graph_camera_shots.py's); the lossy lines follow them.
Result write_shots(const Rows& rows, const std::vector<std::string>& names, const std::string& group = "OffBoard",
                   const std::vector<std::string>& comment = {});

// One shot (graph_camera_shots.convert + lua_line); throws sk8::Error when a mandatory field is missing.
Shot convert_shot(const std::string& name, const Row& row);

// The two halves of convert_shot, for callers that change the Skate 1 values before writing (High Cam):
// graph_camera_shots.convert's dict `o` (Python int / float / bool / str per field, the keys of lua_line's ORDER;
// `lossy` gets convert's notes) and lua_line(name, o).
struct Field {
    enum Kind { kInt, kFloat, kBool, kStr } kind = kInt;
    int64_t i = 0;
    double f = 0;
    bool b = false;
    std::string s;
};
using Fields = std::map<std::string, Field>;
Fields convert_fields(const std::string& name, const Row& row, std::vector<std::string>* lossy);
std::string lua_line(const std::string& name, const Fields& o);

// float(v) of a row value (as convert reads fields): float / int / bool as is, str parsed; throws on None.
double as_float(const Value& v);
// str(v) of a row value as Python prints it ("True", "1.5", "None", ...).
std::string as_str(const Value& v);

// Default_definitions.lua: Skate 1's file (raw bytes) rstripped, "\n\n", the group, every line end CRLF.
std::string definitions_lua(const std::string& skate1_definitions, const std::string& group_text);
// offboard_shots.lua: the group text with CRLF line ends.
std::string crlf(const std::string& text);

} // namespace s3camera_shots
