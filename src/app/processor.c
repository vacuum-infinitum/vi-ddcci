#include "processor.h"
#include "processor_struct.h"
#include "ddc/ci_dev.h"

#include "args.h"
#include "cache.h"
#include "report.h"

extern void process_cmd_probe        (struct processor *proc);
extern void process_cmd_capabilities (struct processor *proc);
extern void process_cmd_vcp          (struct processor *proc);

bool
processor_init(struct processor *proc, i2c_num num, struct reporter *rp)
{
  i32 rc;

  /* try to open /dev/i2c-<num> and
     - probe it for required I2C functionality: I2C_FUNC_I2C
     - probe it for required DDC type:          DDC or E-DDC
     - fetch id to match with the cache entry */
  rc = ddcci_dev_ctor(&proc->dev, num);
  if (rc < 0) {
    if (!arg__force()) {
      /* if there is no /dev/i2c-<num> or
         it lacks required I2C/DDC capabilities
         invalidate cache entry associated with
         /dev/i2c-<num> and stop processing */
      cache_purge(num);
    }

    if (arg__dev_nums_specified()) {
      if (rc == -ENOTSUP)
        report(rp, "/dev/i2c-%u: does not support DDC\n", num);
      else
        report(rp, "/dev/i2c-%u: unusable; %s (%d)\n",
               num, strerror(-rc), -rc);
    }
    return false;
  }

  proc->rp = rp;
  return true;
}

void
processor_fini(struct processor *proc)
{
  ddcci_dev_dtor(&proc->dev);
}

void
processor_exec(struct processor *proc)
{
  switch (arg__cmd_code()) {
    case CMD_PROBE:        process_cmd_probe        (proc); return;
    case CMD_CAPABILITIES: process_cmd_capabilities (proc); return;
    case CMD_VCP:          process_cmd_vcp          (proc); return;
    default:               suicide("unknown command code");
  }
  unreachable();
}
