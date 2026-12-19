#ifndef VG_BENCH_PROBE_HPP_INCLUDED
#define VG_BENCH_PROBE_HPP_INCLUDED

/**
 * \file bench_probe.hpp
 * Timers and counters for the GSSW/dozeu benchmark. Compiled in only with -DVG_BENCH_PROBE.
 * The totals are kept per thread and those of the main thread are written at exit when VG_PROBE is
 * set (a path, or - for stderr), so the instrumented build is run with one thread (vg map -t 1).
 */

#include <cstddef>
#include <cstdint>
#include <cstdio>

#ifdef VG_BENCH_PROBE
#include <x86intrin.h>
#endif

namespace vg {
namespace probe {

enum Id : int {
    MAP_ALIGN_PAIRED,
    GSSW_ALIGN,
    GSSW_FILL,
    GSSW_TRACE,
    DZ_ALIGN,
    DZ_FILL,
    DZ_SCAN,
    DZ_TRACE,
    DZ_ORDER,
    NUM_IDS
};

enum Counter : int {
    GSSW_CELLS,         // GSSW fills every cell: query length * total node length
    DZ_CELL_VECTORS,    // 8 cells each
    DZ_FILL_COLUMNS,    // columns filled by dz_extend/dz_scan (graph positions reached before the band became empty)
    GSSW_FILL_COLUMNS_8BIT,     // columns filled by GSSW with 8-bit scores, up to the column of an overflow
    GSSW_FILL_COLUMNS_16BIT,    // columns filled by GSSW with 16-bit scores (the fill again after an overflow)
    NUM_COUNTERS
};

#ifdef VG_BENCH_PROBE

struct Totals {
    uint64_t ticks[NUM_IDS];
    uint64_t calls[NUM_IDS];
    uint64_t counters[NUM_COUNTERS];
};

// Defined in bench_probe.cpp, so that every instrumented object refers to bench_probe.o and the
// static link keeps it (with its reporter). constinit: read and written without a call.
extern thread_local constinit Totals totals;

inline void add(Counter c, uint64_t v) {
    totals.counters[c] += v;
}

// Cells of a GSSW fill: total node length of the subgraph * query length.
template <typename Graph>
inline void add_gssw_cells(const Graph* graph, uint64_t query_length) {
    uint64_t len = 0;
    for (size_t i = 0; i < graph->size; i++) {
        len += graph->nodes[i]->len;
    }
    add(GSSW_CELLS, len * query_length);
}

// Columns filled by a dz_extend/dz_scan call: dozeu sets rsum of the returned forefront to the
// largest rsum of the incoming forefronts plus the columns filled in the call.
template <typename Forefront>
inline void add_fill_columns(const Forefront* out, const Forefront* const* in, size_t n) {
    if (out == nullptr) {
        return;
    }
    uint32_t base = 0;
    for (size_t i = 0; i < n; i++) {
        base = in[i]->rsum > base ? in[i]->rsum : base;
    }
    add(DZ_FILL_COLUMNS, out->rsum - base);
}

// File for the alignment problems recorded for the kernel comparison: the file named by
// VG_PROBE_RECORD, opened at the first call, or nullptr when the variable is not set.
FILE* record_file();

struct Scope {
    Id id;
    uint64_t t0;
    explicit Scope(Id i) : id(i), t0(__rdtsc()) {}
    ~Scope() {
        totals.ticks[id] += __rdtsc() - t0;
        totals.calls[id]++;
    }
};

#else

inline void add(Counter, uint64_t) {}
template <typename Graph> inline void add_gssw_cells(const Graph*, uint64_t) {}
template <typename Forefront> inline void add_fill_columns(const Forefront*, const Forefront* const*, size_t) {}

struct Scope {
    explicit Scope(Id) {}
};

#endif

}
}

#endif
