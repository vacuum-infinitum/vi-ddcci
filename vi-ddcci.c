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
  count = (usize)(CPU_COUNT(&set));
#else
  count = 0;
  for (usize i = 0; i < CPU_SETSIZE; ++i)
    if (CPU_ISSET(i, &set))
      ++count;
#endif

  return count;
}

struct worker_entry {
  struct processor proc;
  list_node;
};

struct worker {
  struct reporter           *rp;
  list(struct worker_entry)  batch;
  pthread_t                  tid;
  bool                       talive;
  list_node;
};

static void
worker_dtor(struct worker *w)
{
  if (!w)
    return;

  list_dtor(&w->batch);
}

static void *
worker_routine(void *arg)
{
  struct worker       *worker = arg;
  struct worker_entry *entry;

  list_for_each(next, entry, &worker->batch) {
    processor_exec(&entry->proc);
    processor_fini(&entry->proc);
  }

  return nullptr;
}

static bool
process()
{
  struct i2c_num_array const *nums          = arg__dev_nums();
  usize                const  n_nums        = array_size(nums);
  usize                const  n_jobs        = arg__jobs() ?: cpu_count();
  usize                const  n_workers_max = min(n_nums, n_jobs);
  usize                       n_active      = 0;

  LogD("dev nums count:    %zu", n_nums);
  LogD("jobs count:        %zu", n_jobs);
  LogD("workers max count: %zu", n_workers_max);

  if (n_workers_max == 1) {
    LogD("sync process...");

    for (usize i = 0; i < n_nums; ++i) {
      i2c_num          num = array_at(nums, i);
      struct processor proc;

      if (!processor_init(&proc, num, nullptr))
        continue;

      ++n_active;
      processor_exec(&proc);
      processor_fini(&proc);
    }
  } else
  if (n_workers_max >= 2) {
    list(struct worker) worker_list   = list_init(&worker_list);
    struct worker      *worker        = nullptr;
    bool                sync_fallback = false;

    LogD("async process...");

    for (usize i = 0, w = 0; i < n_nums; ++i) {
      i2c_num          num = array_at(nums, i);
      struct processor proc;

      if (!processor_init(&proc, num, nullptr))
        continue;

      ++n_active;
      if (w < n_workers_max) {
        make_alloc_at(&worker,
          .rp    = reporter_acquire(),
          .batch = list_init(&worker->batch));

        list_insert_prev(&worker_list, worker);
        ++w;
      } else {
        worker = list_entry_next(&worker_list, worker) ?: list_first(&worker_list);
      }

      proc.rp = worker->rp;
      list_emplace_prev(&worker->batch, .proc = proc);
    }

    list_for_each_next(worker, &worker_list) {
      i32 rc = pthread_create(&worker->tid, nullptr, worker_routine, worker);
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
      list_for_each_next(worker, &worker_list) {
        if (!worker->talive)
          worker_routine(worker);
      }
    }

    list_for_each_prev(worker, &worker_list) {
      if (!worker->talive)
        continue;

      pthread_join(worker->tid, nullptr);
      worker->talive = false;
    }

    list_dtor_custom(&worker_list, worker_dtor);
  }

  if (!n_active && !arg__dev_nums_specified())
    report(nullptr, "no DDC displays found\n");

  return n_active != 0;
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
