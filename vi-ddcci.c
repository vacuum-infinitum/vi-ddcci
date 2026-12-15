#include "app/args.h"
#include "app/cache.h"
#include "app/report.h"
#include "app/processor.h"
#include "app/processor_struct.h"

#include <vi-lib/containers/list.h>
#include <vi-log/vi-log.h>

#include <pthread.h>
#include <sched.h>

static usize
cpu_count()
{
  cpu_set_t set;
  usize    count;

  if (sched_getaffinity(0, size_of(set), &set) == -1)
    return 1;

#ifdef CPU_COUNT
  count = as_usize(CPU_COUNT(&set));
#else
  count = 0;
  for (usize i = 0; i < CPU_SETSIZE; ++i)
    if (CPU_ISSET(i, &set))
      ++count;
#endif

  return count ?: 1;
}

struct worker_task {
  i2c_num          num;
  struct processor proc;
  list_node;
};

struct worker {
  struct reporter          *rp;
  list(struct worker_task)  batch;
  usize                     n_processed;
  pthread_t                 tid;
  bool                      talive;
};

static void *
worker_routine(void *arg)
{
  struct worker      *worker = arg;
  struct worker_task *task;

  list_for_each_next(task, &worker->batch) {
    if (!processor_init(&task->proc, task->num, worker->rp))
      continue;

    processor_exec(&task->proc);
    processor_fini(&task->proc);
    ++worker->n_processed;
  }

  return nullptr;
}

static bool
process()
{
  struct i2c_num_span const nums          = arg__dev_nums();
  usize               const n_nums        = span_size(&nums);
  usize               const n_jobs        = arg__jobs() ?: cpu_count();
  usize               const n_workers_max = min(n_nums, n_jobs);
  usize                     n_processed   = 0;

  LogD("dev nums count:    %zu", n_nums);
  LogD("jobs count:        %zu", n_jobs);
  LogD("workers max count: %zu", n_workers_max);

  if (n_workers_max == 1) {
    LogD("sync process...");

    for (usize i = 0; i < n_nums; ++i) {
      struct processor proc;
      if (!processor_init(&proc, span_at(&nums, i), nullptr))
        continue;

      processor_exec(&proc);
      processor_fini(&proc);
      ++n_processed;
    }
  } else
  if (n_workers_max >= 2) {
    void               *arena         = nullptr;
    struct worker      *workers       = nullptr;
    struct worker_task *tasks         = nullptr;
    usize               n_workers     = 0;
    bool                sync_fallback = false;

    arena = fixed_arena_calloc(
      fixed_arena_group(struct worker,      { &workers, n_workers_max }),
      fixed_arena_group(struct worker_task, { &tasks,   n_nums        }));
    if (!arena)
      suicide("out of memory");

    LogD("async process...");

    for (usize i = 0; i < n_nums; ++i) {
      struct worker *worker = &workers[i % n_workers_max];

      if (i < n_workers_max) {
        make_at(worker,
          .rp    = reporter_acquire(),
          .batch = list_init(&worker->batch));
        ++n_workers;
      }

      list_insert_prev(&worker->batch,
        make_at(&tasks[i],
          .num = span_at(&nums, i)));
    }

    for (usize w = 0; w < n_workers; ++w) {
      struct worker *worker = &workers[w];
      i32            rc;

      rc = pthread_create(&worker->tid, nullptr, worker_routine, worker);
      if (rc != 0) {
        LogErrno("pthread_create failure", rc);
        worker->talive = false;
        sync_fallback  = true;
        continue;
      }

      worker->talive = true;
    }

    if (sync_fallback) {
      LogW("sync fallback process...");
      for (usize w = 0; w < n_workers; ++w) {
        struct worker *worker = &workers[w];

        if (!worker->talive)
          worker_routine(worker);
      }
    }

    for (usize w = n_workers; w-- > 0;) {
      struct worker *worker = &workers[w];

      if (worker->talive) {
        pthread_join(worker->tid, nullptr);
        worker->talive = false;
      }

      n_processed += worker->n_processed;
    }

    free(arena);
  }

  if (!n_processed && !arg__dev_nums_specified())
    report(nullptr, "no DDC displays found\n");

  return n_processed != 0;
}

i32
main(i32 argc, char **argv)
{
  bool success;
  args_init(argc, argv);
  cache_init(arg__cache_prefix());
  report_init(stdout);

  success = process();
  report_flush();

  report_fini();
  cache_fini();
  args_fini();
  return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
