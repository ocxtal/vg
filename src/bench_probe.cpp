#include "bench_probe.hpp"

#ifdef VG_BENCH_PROBE

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace vg {
namespace probe {

Slot slots[MAX_THREADS];

namespace {

const char* id_names[NUM_IDS] = {
    "map_align_multi", "map_align_paired", "map_pair_consistent", "map_pair_rescue", "map_align_to_graph", "gssw_align", "gssw_graph", "gssw_fill", "gssw_trace",
    "dz_align", "dz_pack", "dz_fill", "dz_scan", "dz_trace", "dz_order"
};

const char* counter_names[NUM_COUNTERS] = {
    "gssw_cells", "gssw_nodes", "dz_fill_bases", "dz_query_bases", "dz_cell_vectors",
    "dz_rlen_1", "dz_rlen_2_4", "dz_rlen_5_8", "dz_rlen_9_16", "dz_rlen_17_32", "dz_rlen_33_up",
    "gssw_align_query_bases", "dz_align_query_bases"
};

// TSC ticks are converted to seconds with the TSC rate measured against steady_clock over the
// process lifetime.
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
        std::fprintf(out, "thread\tname\tcalls\tseconds\n");
        for (int t = 0; t < MAX_THREADS; t++) {
            const Slot& s = slots[t];
            for (int i = 0; i < NUM_IDS; i++) {
                if (s.calls[i]) {
                    std::fprintf(out, "%d\t%s\t%llu\t%.9f\n", t, id_names[i], (unsigned long long) s.calls[i],
                                 s.ticks[i] * ns_per_tick * 1e-9);
                }
            }
            for (int c = 0; c < NUM_COUNTERS; c++) {
                if (s.counters[c]) {
                    std::fprintf(out, "%d\t%s\t%llu\t0\n", t, counter_names[c], (unsigned long long) s.counters[c]);
                }
            }
        }
        if (out != stderr) {
            std::fclose(out);
        }
    }
};

Reporter reporter;

}

}
}

#endif
