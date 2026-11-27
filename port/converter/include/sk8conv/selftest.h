// Whole-data-set self tests. Each returns a human-readable report and the number of failures.
#pragma once
#include "sk8conv/job.h"

#include <string>

namespace sk8 {

struct TestResult {
    std::string report;
    uint64_t failures = 0;
};

struct TestOptions {
    unsigned threads = 0;
    ProgressFn progress;
    std::string temp_dir;       // big-test writes one repacked archive at a time here
    int effort = 8;             // RefPack effort for the repack
};

// M2: every .big under root: table/.bh consistency, decompressed sizes, exact rebuild from the
// stored members (must equal the original .big and .bh byte for byte), then a full repack with
// our RefPack encoder to a temp file that is re-opened and compared member by member.
TestResult test_bigs(const std::string& root, const TestOptions& opt);

// M3: every arena (loose, in .big, in .xsf): parse; write xb2 == input; write w32, re-parse,
// write xb2 == input; grow and re-align objects, re-parse and check every object survived.
TestResult test_arenas(const std::string& root, const TestOptions& opt);

// M5: every object of every described type: BE -> LE -> BE equals the input, and the whole-arena
// conversion round trip (xb2 -> w32 -> xb2) for arenas whose types are all described.
TestResult test_swap(const std::string& root, const TestOptions& opt);

// Field-description framework checks on hand-built objects (array counts, object-relative
// pointers, double-claim detection, the atom table description, which no shipped arena uses).
TestResult test_typedesc_synthetic();

// RefPack codec checks on synthetic data (edge cases the data set may not cover).
TestResult test_refpack_synthetic();

} // namespace sk8
