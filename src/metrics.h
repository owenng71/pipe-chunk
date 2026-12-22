#ifndef METRICS_H
#define METRICS_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "queue.h"

typedef struct metrics metrics_t;

typedef struct metrics_summary {
    uint64_t bytes;          /* writer total: len of completed unique output records */
    uint64_t blocks;         /* writer total: completed unique output records */
    uint64_t wall_ns;        /* pipeline CLOCK_MONOTONIC start -> output/manifest fsync */
    bool     have_latency;   /* false means no valid latency values */
    uint64_t lat_p50_ns;
    uint64_t lat_p99_ns;
    bool     have_io_call;   /* false means io_call_s prints n/a */
    uint64_t io_call_ns;
    bool     have_resources; /* false means CPU/RSS fields print n/a */
    double   cpu_user_s;
    double   cpu_sys_s;
    uint64_t peak_rss_kb;
} metrics_summary_t;

/* Current CLOCK_MONOTONIC time in ns. 0, or -1 with errno. */
int metrics_now_ns(uint64_t *out_ns);

/* NULL prefix: no CSV files and no occupancy monitor. NULL with errno on failure. */
metrics_t *metrics_create(bool enabled, const char *prefix);

/* Gives the calling thread its own counters inside m. 0, or -1 with errno. */
int metrics_thread_register(metrics_t *m);

/* Detaches the calling thread; m keeps its counters until metrics_destroy. */
void metrics_thread_unregister(void);

/* Adds time spent in one I/O call to the calling thread's counter. No-op if the thread is not registered. */
void metrics_io_add(uint64_t elapsed_ns);

/* Writer only: records one block's latency. -1 with EINVAL if completion_ns < t_read_ns; out of memory
 * drops the sample and still returns 0. */
int metrics_record_block(metrics_t *m, uint64_t t_read_ns,
                         uint64_t completion_ns);

/* Starts the thread that samples q1/q2 sizes every 10 ms; the queues must outlive metrics_monitor_stop.
 * 0, or -1 with errno. */
int metrics_monitor_start(metrics_t *m, bq_t *q1, bq_t *q2,
                          uint64_t run_origin_ns);

/* Stops and joins the monitor; the samples stay in m. 0, or -1 with errno. */
int metrics_monitor_stop(metrics_t *m);

/* Call after every registered thread has been joined: fills summary from m. 0, or -1 with errno. */
int metrics_merge(metrics_t *m, metrics_summary_t *summary);

/* Writes PREFIX.summary.csv and PREFIX.occupancy.csv (nothing without a prefix). 0, or -1 with errno. */
int metrics_write_csv(metrics_t *m, const metrics_summary_t *summary);

/* Prints the one-line summary to stderr. */
void metrics_print_summary(const metrics_summary_t *summary);

/* Frees m. Call only after every thread using it has stopped. */
void metrics_destroy(metrics_t *m);

#endif
