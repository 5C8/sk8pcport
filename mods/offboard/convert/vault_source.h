// mods/offboard/convert/vault_source.h - the OffBoard vault's source: retail Skate 3 values in the mod's own
// (sk83_na_m) class schema. Port of mods/offboard/tools/data/vault_retail.py (Schema, Source; its docstring holds
// the rules) and vault_offboard.py names().
#pragma once
#include "sk8mods/convert/s3vault.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace sk8mods_conv {
struct Skate3Copy;
}

namespace offboard_conv {

// tables/vault_schema.tsv (compiled in).
struct VaultSchema {
    struct Class {
        uint64_t id = 0;
        std::string name;
        uint32_t layout = 0;
        uint16_t h7 = 0, h8 = 0;
    };
    struct RowDef {
        uint64_t id = 0;
        std::string name;
        uint64_t parent = 0;
    };
    std::vector<Class> classes;                                   // TSV order
    std::map<uint64_t, std::vector<s3vault::Field>> fields;       // per class, TSV order
    std::map<uint64_t, std::vector<RowDef>> rows;
    std::vector<std::pair<std::string, uint32_t>> types;
    const Class& cls(uint64_t id) const;
};
const VaultSchema& vault_schema();

// tables/attrib_names_used.txt (compiled in): the non-comment lines.
const std::vector<std::string>& vault_table_names();

// vault_offboard.py names(): the table names + the spec's class / field names, as a fresh dictionary.
void add_build_names(s3vault::Names& n);

// vault_retail.py Source over the player's retail db.big.
class VaultSource {
public:
    explicit VaultSource(const sk8mods_conv::Skate3Copy& s3);

    s3vault::Names names;                       // the Source's names (build names + retail strings + schema names)
    std::unique_ptr<s3vault::Database> r;       // retail skaterschema + skatercollections
    const VaultSchema& schema;

    const std::vector<s3vault::Field>& fields(uint64_t cid) const { return schema.fields.at(cid); }
    std::vector<uint64_t> class_collections(uint64_t cid) const;
    bool has_row(uint64_t cid, uint64_t kid) const { return parent_.count({cid, kid}) != 0; }
    uint64_t parent(uint64_t cid, uint64_t kid) const;
    uint32_t key_shift(uint64_t cid, uint64_t kid) const { return r->key_shift(cid, kid); }
    bool is_schema_type(uint64_t type_id) const { return type_names_.count(type_id) != 0; }
    const std::map<uint64_t, std::string>& type_names() const { return type_names_; }
    const s3vault::Field* retail_field(uint64_t cid, uint64_t key) const;

    // Rule 4 (+5): resolves like the game on retail's rows; filtered arrays on entries.
    s3vault::RawValue raw_value(uint64_t cid, uint64_t kid, const s3vault::Field& f);
    // Rule 3 (+5): the row record the build writes (cached).
    const s3vault::Row& row(uint64_t cid, uint64_t kid);

    std::vector<std::string> report() const;    // vault_retail.py Source.report()

private:
    std::map<uint64_t, std::string> type_names_;
    std::map<std::pair<uint64_t, uint64_t>, uint64_t> parent_;
    std::set<uint64_t> ext_;
    std::map<std::pair<uint64_t, uint64_t>, s3vault::Field> rf_;
    std::vector<std::pair<std::string, std::string>> missing_;
    struct Filter {
        std::set<uint64_t> rows;
        uint32_t off = 0;
    };
    std::map<std::pair<uint64_t, uint64_t>, Filter> filter_;
    std::set<std::tuple<std::string, std::string, std::string, int, int>> filtered_;
    std::map<std::pair<uint64_t, uint64_t>, s3vault::Row> rows_;
    std::vector<uint8_t> filter_array(uint64_t cid, uint64_t kid, uint64_t key, const std::vector<uint8_t>& raw);
};

} // namespace offboard_conv
