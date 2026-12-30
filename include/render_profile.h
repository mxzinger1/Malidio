#ifndef GD_RENDER_PROFILE_H
#define GD_RENDER_PROFILE_H
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
enum { GD_FAST, GD_FALLBACK, GD_MODERN, GD_IMMEDIATE, GD_STREAM, GD_UPLOAD, GD_COMPILE, GD_LINK, GD_FINISH, GD_FRAMEBUFFER_BIND, GD_FRAMEBUFFER_BLIT, GD_READBACK, GD_INDEX_SCAN, GD_DIAGNOSTIC, GD_SELECT, GD_SETUP, GD_ATTRIB, GD_DRAW, GD_METRICS };
enum {
    GD_PROGRAM,
    GD_PIPELINE,
    GD_POINTS,
    GD_LAYOUT,
    GD_INDICES,
    GD_BOUNDS,
    GD_MATERIAL,
    GD_INSTANCE,
    GD_REASONS
};
enum {
    GD_LAYOUT_FLAT,
    GD_LAYOUT_INDEXED_QUADS,
    GD_LAYOUT_MODE,
    GD_LAYOUT_NO_POS,
    GD_LAYOUT_RECT,
    GD_LAYOUT_FORMAT,
    GD_LAYOUT_REASONS
};
typedef struct GDMetric {
    uint64_t calls, ns, maximum, bytes, stalls;
} GDMetric;
typedef struct GDRenderProfile {
    uint64_t dsaOps,dsaRestores,dsaReused;
    bool enabled;
    GDMetric metric[GD_METRICS];
    uint64_t persistentUploads, persistentStores, persistentPages, persistentBusy, persistentFailures;
    uint64_t reject[GD_REASONS], layoutReject[GD_LAYOUT_REASONS], orphans, driverErrors;
} GDRenderProfile;
static inline uint64_t gd_profile_now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + t.tv_nsec;
}
static inline uint64_t gd_profile_start(const GDRenderProfile *p) {
    return p->enabled ? gd_profile_now() : 0;
}
static inline void gd_profile_end(GDRenderProfile *p, unsigned kind, uint64_t start, uint64_t bytes) {
    if (!start)
        return;
    GDMetric *m = &p->metric[kind];
    uint64_t ns = gd_profile_now() - start;
    ++m->calls;
    m->ns += ns;
    m->bytes += bytes;
    if (ns > m->maximum)
        m->maximum = ns;
    if (ns >= 1000000ull)
        ++m->stalls;
}
#endif
