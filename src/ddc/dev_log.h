#ifndef __DDC__DEV_LOG_H
#define __DDC__DEV_LOG_H

#include <vi-log/vi-log.h>

#define __dev_log(lvl, dev, fmt, ...) \
  Log ## lvl ("<%u> " fmt, dev_log_num(dev), ##__VA_ARGS__)

#define dev_loge(dev, fmt, ...) __dev_log(E, dev, fmt, ##__VA_ARGS__)
#define dev_logw(dev, fmt, ...) __dev_log(W, dev, fmt, ##__VA_ARGS__)
#define dev_logi(dev, fmt, ...) __dev_log(I, dev, fmt, ##__VA_ARGS__)
#define dev_logd(dev, fmt, ...) __dev_log(D, dev, fmt, ##__VA_ARGS__)
#define dev_logt(dev, fmt, ...) __dev_log(T, dev, fmt, ##__VA_ARGS__)

#define dev_log_errno(dev, fmt, err, ...)    \
  dev_loge(dev, fmt ": %s (%d)",             \
           ##__VA_ARGS__,                    \
           strerror((i32)(err)), (i32)(err))

#endif // __DDC__DEV_LOG_H
