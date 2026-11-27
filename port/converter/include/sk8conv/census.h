// Census of every arena in a data set: which object types ship, how many, how big, in which
// base resource. Writes TSV tables and a text summary.
#pragma once
#include "sk8conv/job.h"

#include <string>

namespace sk8 {

struct CensusOptions {
    unsigned threads = 0;
    ProgressFn progress;
    std::string out_dir;        // census_types.tsv, census_arenas.tsv, census_files.tsv, census_summary.txt
};

struct CensusResult {
    std::string summary;        // also written to census_summary.txt
    uint64_t arenas = 0, failures = 0, unknown_types = 0, undescribed_types = 0;
};

CensusResult run_census(const std::string& root, const CensusOptions& opt);

} // namespace sk8
