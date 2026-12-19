#include "bench_probe.hpp"

#ifdef VG_BENCH_PROBE

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Counted in deps/gssw/src/gssw.c (compiled with -DVG_BENCH_PROBE in CFLAGS) for this thread.
extern "C" __thread uint64_t gssw_probe_columns[2];

namespace vg {
namespace probe {

thread_local constinit Totals totals = {};

FILE* record_file() {
    static FILE* file = [] {
        const char* dest = std::getenv("VG_PROBE_RECORD");
        return dest == nullptr || *dest == '\0' ? nullptr : std::fopen(dest, "w");
    }();
    return file;
}

namespace {

const char* id_names[NUM_IDS] = {
    "map_align_paired", "gssw_align", "gssw_fill", "gssw_trace",
    "dz_align", "dz_fill", "dz_scan", "dz_trace", "dz_order"
};

const char* counter_names[NUM_COUNTERS] = {
    "gssw_cells", "dz_cell_vectors", "dz_fill_columns", "gssw_fill_columns_8bit", "gssw_fill_columns_16bit"
};

// TSC ticks are converted to seconds with the TSC rate measured against steady_clock over the
// process lifetime. The report runs at exit in the main thread and prints the totals of that thread
// (in the "thread" column, always 0).
struct Reporter {
    uint64_t tsc0;
    std::chrono::steady_clock::time_point wall0;

    Reporter() : tsc0(__rdtsc()), wall0(std::chrono::steady_clock::now()) {}

    ~Reporter() {
        const char* dest = std::getenv("VG_PROBE");
        if (dest == nullptr || *dest == '\0') {
            return;
        }
        double wall_ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - wall0).count();
        double ns_per_tick = wall_ns / (double) (__rdtsc() - tsc0);

        FILE* out = std::strcmp(dest, "-") == 0 ? stderr : std::fopen(dest, "w");
        if (out == nullptr) {
            return;
        }
        std::fprintf(out, "# vg bench probe: process_wall_s=%.6f ns_per_tick=%.6f\n", wall_ns * 1e-9, ns_per_tick);
        totals.counters[GSSW_FILL_COLUMNS_8BIT] = gssw_probe_columns[0];
        totals.counters[GSSW_FILL_COLUMNS_16BIT] = gssw_probe_columns[1];
        std::fprintf(out, "thread\tname\tcalls\tseconds\n");
        for (int i = 0; i < NUM_IDS; i++) {
            if (totals.calls[i]) {
                std::fprintf(out, "0\t%s\t%llu\t%.9f\n", id_names[i], (unsigned long long) totals.calls[i],
                             totals.ticks[i] * ns_per_tick * 1e-9);
            }
        }
        for (int c = 0; c < NUM_COUNTERS; c++) {
            if (totals.counters[c]) {
                std::fprintf(out, "0\t%s\t%llu\t0\n", counter_names[c], (unsigned long long) totals.counters[c]);
            }
        }
        if (out != stderr) {
            std::fclose(out);
        }
        if (record_file() != nullptr) {
            std::fclose(record_file());
        }
    }
};

Reporter reporter;

}

}
}

#endif
