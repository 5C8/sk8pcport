// The input data set as a flat, deterministic list of "blobs": every loose file, every .big
// member and every .xsf record, in sorted order. Tools (census, self-tests, the converter) walk
// this list on worker threads and store results by blob index.
#pragma once
#include "sk8conv/big.h"
#include "sk8conv/io.h"
#include "sk8conv/job.h"
#include "sk8conv/stream.h"
#include "sk8conv/ps3iso.h"
#include "sk8conv/xiso.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sk8 {

enum class BlobKind { Loose, BigMember, XsfRecord };
const char* blob_kind_name(BlobKind k);

struct BlobInfo {
    BlobKind kind = BlobKind::Loose;
    size_t index = 0;            // position in DataSet::blobs
    uint32_t container = 0;      // index into DataSet::containers
    uint32_t item = 0;           // member / record index inside the container
    std::string name;            // member name, or the record's asset id as 16 hex digits; "" for loose
    uint64_t stored_size = 0;
    uint64_t asset_id = 0;       // xsf records
};

struct Blob {
    const BlobInfo* info = nullptr;
    std::string path;            // "<container rel path>" or "<container>:<member>"
    bool is_arena = false;       // RW4 magic at the start (after decompression)
    bool loaded = false;         // data holds the whole (decompressed) blob
    bool was_compressed = false;
    std::vector<uint8_t> data;
    std::string error;           // non-empty: reading / decompressing failed
};

struct WalkOptions {
    unsigned threads = 0;
    ProgressFn progress;         // progress in stored bytes
    const char* stage = "walk";
    // true: uncompressed non-arena blobs are reported with loaded == false and not read (the
    // movies, music and audio banks are several GB). Compressed ones are always decompressed.
    bool arenas_only = true;
};

class DataSet {
public:
    struct Container {
        std::string rel;                         // relative to the root, '/' separators
        BlobKind kind = BlobKind::Loose;
        std::unique_ptr<BigArchive> big;
        std::unique_ptr<InputFile> file;         // xsf
        XsfFile xsf;
        std::string error;                       // container could not be opened / scanned
    };
    std::string root;
    std::vector<Container> containers;
    std::vector<BlobInfo> blobs;

    // Lists the tree and reads every .big table and .xsf record table.
    static std::unique_ptr<DataSet> scan(const std::string& root);
    std::string blob_path(const BlobInfo& b) const;
    Blob load(const BlobInfo& b, bool arenas_only) const;
    void for_each(const WalkOptions& opt, const std::function<void(const Blob&, unsigned worker)>& fn) const;
};

// ---- game sources (what a person points the first-run import at)

// PARAM.SFO of a PS3 game (PS3_GAME/PARAM.SFO): the keys the converter reports.
struct Ps3Sfo {
    bool ok = false;
    std::string error, title, title_id, version, app_ver, category, system_ver;
};
Ps3Sfo read_param_sfo(const std::string& path);

// The game as a person chose it. Xbox 360: a disc image (.iso, read in place through xiso.h), the disc's root
// folder (default.xex + data/) or the data folder itself. PS3 (docs/ps3_source.md): a disc image (.iso, ISO 9660,
// read in place through ps3iso.h, decrypted or with its disc key), the extracted disc's root
// folder (PS3_DISC.SFB + PS3_GAME/), PS3_GAME, PS3_GAME/USRDIR or the data folder itself. open_game_source checks
// it is Skate and finds the data folder; an image stays mounted while the object lives.
struct GameSource {
    enum class Kind { DiscImage, Folder };
    enum class Platform { Xbox360, PS3 };
    Kind kind = Kind::Folder;
    Platform platform = Platform::Xbox360;
    Ps3Sfo sfo;                  // PS3: PARAM.SFO (sfo.ok false when only the data folder was given)
    std::string input;           // as given
    std::string data_root;       // the data folder as io.h reads it ("<iso>::data" inside an image)
    std::string mount;           // image mount prefix, "" for folders
    XexInfo xex;                 // default.xex (xex.ok false when the folder is the data folder itself)
    Ps3ImageInfo ps3_image;      // PS3 disc image: region table / decryption (kind == DiscImage only)
    uint64_t data_files = 0, data_bytes = 0;
    std::string build;           // which data build this is (kBuild* below)
    std::string description() const;   // one line for logs / the completion marker
    ~GameSource();
};

// Skate (Xbox 360), title id 0x45410813 ("EA" 0x0813; the same in the 2007-10-11 build and on the retail disc).
constexpr uint32_t kSkateTitleId = 0x45410813;
// Data builds the converter knows (GameSource::build): the build the PC executable's code
// matches (default.xex linked 2007-10-12, the "sk8_na_zd" tree) and the retail disc (2007-08-22).
extern const char* const kBuildDev1011;
extern const char* const kBuildRetail;
extern const char* const kBuildUnknown;
// PS3 builds: the US disc (BLUS30059, VERSION 01.01, files dated 2007-08-29); other PS3 copies of Skate are
// "ps3-<TITLE_ID>" (not examined; converted the same way).
extern const char* const kBuildPs3Us;
// The European disc (BLES00125): the US data plus French / German speech and movies, French / German / Italian /
// Spanish text packs (docs/ps3_source.md "European disc").
extern const char* const kBuildPs3Eu;
// PS3 title ids of Skate (PARAM.SFO TITLE_ID): BLUS30059 (US), BLES00125 (Europe), both examined.
bool is_skate_ps3_title(const std::string& title_id, const std::string& title);

// Returns nullptr and a message meant for a person when `path` is not the Skate game (Xbox 360 or PS3).
std::unique_ptr<GameSource> open_game_source(const std::string& path, std::string* error);

} // namespace sk8
