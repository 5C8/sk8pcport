// Registry of non-arena file formats (vaults, Apt, fonts, localisation, CAC recipes, shaders, ...).
//
// A format registers a matcher and a converter. classify() asks the registry first for every file
// kind that is not a container / table / arena; a matching format turns the file into
// ItemKind::Convert, and the tree driver calls `convert` on the whole (decompressed) file:
//   - Converted: `out` is written (loose) or packed in place of the member (archive),
//   - Pending:   nothing is written loose; inside an archive the member is carried over as it was
//                and the archive is marked incomplete (same rule as an unconvertible arena).
// A converter must never return Converted for data whose endian content it cannot fully describe.
//
// Adding a format: a new src/fmt_<name>.cpp with `void register_fmt_<name>()` that calls
// register_file_format(); declare it below and call it in register_all_file_formats()
// (src/fileconv.cpp). The `source` text joins the converter stamp, so changing it re-converts.
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace sk8 {

// Reads another file of the same container (archive member, by its stored name) or, for a loose
// file, a file relative to the data root. Returns false when there is none.
using SiblingReader = std::function<bool(const std::string& name, std::vector<uint8_t>* data)>;

struct FileConvInput {
    std::string rel;              // name as stored (archive member name or path relative to the root)
    const std::vector<uint8_t>* data = nullptr;   // whole file, decompressed
    SiblingReader sibling;        // may be empty
};

struct FileConvResult {
    enum Status { Converted, Pending } status = Pending;
    std::vector<uint8_t> out;
    std::string why;              // reason when Pending; note when Converted (may be empty)
};

struct FileFormat {
    const char* name;             // short id ("vault", "apt", ...)
    const char* reason;           // classification text shown in reports
    const char* source;           // game reader, file:line (joins the converter stamp)
    // `lower_name` is the lower-cased base name, `ext` the lower-cased extension with the dot;
    // `head` is the first bytes of the (decompressed) file.
    bool (*match)(const std::string& rel, const std::string& lower_name, const std::string& ext,
                  const uint8_t* head, size_t len);
    FileConvResult (*convert)(const FileConvInput& in);
    // Optional check of a conversion (round trip back to the input, value plausibility): ""
    // when it passes, else what failed. Used by `sk8convert fmt-test`.
    std::string (*verify)(const FileConvInput& in, const FileConvResult& r) = nullptr;
};

void register_file_format(const FileFormat& f);
void register_all_file_formats();
// First registered format that matches (registration order), or nullptr.
const FileFormat* find_file_format(const std::string& rel, const uint8_t* head, size_t len);
std::vector<const FileFormat*> all_file_formats();

// Which console's files a tree holds (docs/ps3_source.md). Both are big-endian with the same container formats;
// a few formats differ by platform (arenas .psg, colour cubes, audio codecs, shader objects, ...).
enum class SourcePlatform : uint8_t { Xbox360, PS3 };
const char* source_platform_name(SourcePlatform p);   // "xbox360" / "ps3"
// PS3 when the data tree holds PS3 arenas or streams (.psg, .rps3, .psf), else Xbox 360. Lists the tree only.
SourcePlatform detect_source_platform(const std::string& data_root);

// Run-time configuration used by some formats.
struct FileConvConfig {
    // Platform of the tree being converted. Set by the tree driver / fmt-test (detect_source_platform) before any
    // conversion starts; one tree per process.
    SourcePlatform platform = SourcePlatform::Xbox360;
    // Root of the PC shader tree (holds data/render/shaders/{debug,final}/<name>.o RWSH
    // containers). Empty: pc_shader_lookup, and without that shader members stay pending.
    std::string pc_shader_root;
    // The PC shader containers built into the executable (sk8convert: cli/embedded_shaders.cpp), used when
    // pc_shader_root is empty. rel = "data/render/shaders/<variant>/<name>" (lower case). Set before any
    // conversion starts; called from the worker threads.
    std::function<bool(const std::string& rel, std::vector<uint8_t>* out)> pc_shader_lookup;
};
// The PC container data/render/shaders/<variant>/<name> from pc_shader_root, else from pc_shader_lookup.
bool read_pc_shader(const std::string& rel, std::vector<uint8_t>* out);
FileConvConfig& file_conv_config();

// `sk8convert fmt-test <root>`: every blob (loose file, .big member) that a registered format
// matches is converted and verified; per format: files, converted, pending (with reasons),
// verify failures. `only` limits the run to one format name.
struct TestResult;
struct TestOptions;
TestResult test_file_formats(const std::string& root, const TestOptions& opt, const std::string& only);

// formats (one per src/fmt_*.cpp)
void register_fmt_misc();         // fmt_misc.cpp: Localizer, LOCH, ICE, subtitles, scene, progression
void register_fmt_font();         // fmt_font.cpp: .gfn
void register_fmt_recipe();       // fmt_recipe.cpp: CAC .recipe / .parts / .strings
void register_fmt_shader();       // fmt_shader.cpp: Xenos .o -> PC RWSH
void register_fmt_vault();        // fmt_vault.cpp: attribsys .vlt / .bin
void register_fmt_apt();          // fmt_apt.cpp: Apt .apt / .const / .geo
// audio / movie data the Xbox wrote in its own byte order (docs/endianness_audit.md)
void register_fmt_aud_aems();     // fmt_aud_aems.cpp: AEMS module banks (.abk) incl. the S10A offset table
void register_fmt_aud_spch();     // fmt_aud_spch.cpp: speech event databases (.evt), bank headers (.hdr), stream headers (.sth), subtitle tables (.hla)
void register_fmt_aud_path();     // fmt_aud_path.cpp: PathFinder maps (.mpf), music streams (.mus), Csis interfaces (.csi)
void register_fmt_aud_misc();     // fmt_aud_misc.cpp: splicer (.bnk), grain banks (.grain), emitters (.ems), mix maps (.mxb), movie audio (.vp6 SCDl)

// Converts the members of an archive nested inside another (Skate 1: the speech header / stream header archives)
// in place: every member a registered format converts must keep its size, so the nested archive keeps its layout.
// Returns false (and `why`) when a member fails or changes size; *changed tells whether any member was converted.
bool convert_nested_big(const std::vector<uint8_t>& in, std::vector<uint8_t>* out, bool* changed, std::string* why);
void register_fmt_abin();         // fmt_abin.cpp: animation databases .abin
void register_fmt_colourcube();   // fmt_colourcube.cpp: colour-grading cubes .rgb
void register_fmt_inputcfg();     // fmt_inputcfg.cpp: PS3 input.cfg -> Xbox driver buttons

} // namespace sk8
