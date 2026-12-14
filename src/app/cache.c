#include "cache.h"

#include "ddc/ci_dev.h"
#include "ddc/ci_dev_struct.h"

#include <vi-lib/vi-lib.h>
#include <vi-log/vi-log.h>

#include <sys/fcntl.h>
#include <sys/stat.h>
#include <ftw.h>

#if 1  //>> TODO: move to vi-lib

static ssize_t
read_all(i32 fd, u8 **pdata);

#endif //<< TODO: move to vi-lib

#define PROP_CAPABILITIES "capabilities"
#define PROP_BASE_EDID_MD "base-edid-md"

static char *__path = nullptr;

static inline char *
entry_dir_path(i2c_num num)
{
  return strfmt("%s/i2c-%u", __path, num);
}

static inline char *
entry_prop_path(i2c_num num, char const *prop)
{
  return strfmt("%s/i2c-%u/%s", __path, num, prop);
}

static i32
entry_purge_node(char        const *path,
                 struct stat const *st,
                 i32                flag,
                 struct FTW        *ftw)
{
  char const *name = strrchr(path, '/');
  i32         rc;

  discard(st, flag, ftw);

  if (!name) {
    LogE("malformed entry path");
    return -1;
  }

  ++name;
  if (memcmp(name, "i2c-", 4)
   && memcmp(name, PROP_CAPABILITIES, size_of(PROP_CAPABILITIES) - 1)
   && memcmp(name, PROP_BASE_EDID_MD, size_of(PROP_BASE_EDID_MD) - 1)) {
    LogW("unknown entry node: %s", path);
    return 0;
  }

  LogI("purging entry node: %s", path);
  rc = remove(path);
  if (rc < 0 && errno != ENOTEMPTY)
    LogErrno("failed to purge entry node", errno);

  return rc;
}

static i32
entry_check_base_edid_md(i2c_num num, struct edid_base const *edid)
{
  char const * const prop = PROP_BASE_EDID_MD;

  char    *path;
  u8       hash[MD_DIGEST_SIZE];
  u8       read_hash[size_of(hash)];
  char     read_hash_str[size_of(hash) * 2 + 2];
  ssize_t  read_rc;
  i32      rc, fd;

  path = entry_prop_path(num, prop);
  if (!path)
    return -ENOMEM;

  fd = open(path, O_RDONLY);
  if (fd < 0) {
    rc = -errno;
    if (rc != -ENOENT)
      LogErrno("<%u> failed to open %s property", -rc, num, prop);
    goto __setfree_path;
  }

  read_rc = read(fd, read_hash_str, size_of(read_hash_str));
  if (read_rc != (ssize_t)(size_of(read_hash_str) - 1)
   || read_hash_str[read_rc - 1] != '\n') {
    rc = (read_rc < 0) ? -errno : -EIO;
    LogE("<%u> failed to read %s property", num, prop);
    goto __close_fd;
  }
  read_hash_str[read_rc - 1] = '\0';

  if (!from_xstring(size_of(read_hash), read_hash, read_hash_str)) {
    LogE("<%u> %s property is malformed", num, prop);
    rc = -EPERM;
    goto __close_fd;
  }

  md5_hash(hash, edid, size_of(*edid));
  if (memcmp(hash, read_hash, size_of(hash)) != 0) {
    rc = -EINVAL;
    goto __close_fd;
  }

  rc = 0;
__close_fd:
  close(fd);
__setfree_path:
  setfree(path);
  return rc;
}

static i32
entry_store_base_edid_md(i2c_num num, struct edid_base const *edid)
{
  char const * const prop = PROP_BASE_EDID_MD;

  char    *path;
  u8       hash[MD_DIGEST_SIZE];
  char     hash_str[size_of(hash) * 2 + 1];
  i32      rc, fd;
  ssize_t  wrc;

  path = entry_prop_path(num, prop);
  if (!path)
    return -ENOMEM;

  fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0664);
  if (fd < 0) {
    rc = -errno;
    LogErrno("<%u> failed to open %s property", -rc, num, prop);
    goto __setfree_path;
  }

  md5_hash(hash, edid, size_of(*edid));
  to_xstring(size_of(hash), hash, hash_str);
  hash_str[size_of(hash_str) - 1] = '\n';

  wrc = write(fd, hash_str, size_of(hash_str));
  if (wrc < 0 || (usize)(wrc) != size_of(hash_str)) {
    rc = (wrc < 0) ? -errno : -EIO;
    LogErrno("<%u> failed to write %s property", -rc, num, prop);
    goto __close_fd;
  }

  rc = 0;
__close_fd:
  close(fd);
__setfree_path:
  setfree(path);
  return rc;
}

static i32
entry_load_capabilities(i2c_num num, struct ddcci_caps_string *caps)
{
  char const * const prop = PROP_CAPABILITIES;

  char    *path;
  u8      *read_data;
  ssize_t  read_size;
  i32      rc, fd;

  path = entry_prop_path(num, prop);
  if (!path)
    return -ENOMEM;

  fd = open(path, O_RDONLY);
  if (fd < 0) {
    rc = -errno;
    if (rc != -ENOENT)
      LogErrno("<%u> failed to open %s property", -rc, num, prop);
    goto __setfree_path;
  }

  read_data = nullptr;
  read_size = read_all(fd, &read_data);
  if (read_size <= 0) {
    rc = (read_size < 0) ? (i32)(read_size) : -ENODATA;
    LogErrno("<%u> failed to read %s property", -rc, num, prop);
    goto __close_fd;
  }

  read_data[read_size - 1] = '\0';
  caps->data = (char *)(read_data);
  caps->size = (usize)(read_size);

  rc = 0;
__close_fd:
  close(fd);
__setfree_path:
  setfree(path);
  return rc;
}

static i32
entry_store_capabilities(i2c_num num, struct string_view caps)
{
  char const * const prop = PROP_CAPABILITIES;

  char    *path;
  i32      rc, fd;
  ssize_t  wrc;

  path = entry_prop_path(num, prop);
  if (!path)
    return -ENOMEM;

  fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0664);
  if (fd < 0) {
    rc = -errno;
    LogErrno("<%u> failed to open %s property", -rc, num, prop);
    goto __setfree_path;
  }

  wrc = write(fd, caps.data, caps.size);
  if (wrc < 0 || (usize)(wrc) != caps.size) {
    rc = (wrc < 0) ? -errno : -EIO;
    LogErrno("<%u> failed to write %s property", -rc, num, prop);
    goto __close_fd;
  }
  wrc = write(fd, char2s('\n'), 1);
  if (wrc < 0 || (usize)(wrc) != 1) {
    rc = (wrc < 0) ? -errno : -EIO;
    LogErrno("<%u> failed to write %s property terminator", -rc, num, prop);
    goto __close_fd;
  }

  rc = 0;
__close_fd:
  close(fd);
__setfree_path:
  setfree(path);
  return rc;
}

void
cache_init(char const *prefix)
{
  struct stat st;

  if (strempty(prefix)) {
    LogI("cache disabled");
    return;
  }

  __path = strfmt("%s/vi-ddcci-cache", prefix);
  if (!__path) {
    LogE("failed to make cache path");
    return;
  }

  if (mkdir(__path, 0775) != 0) {
    if (errno != EEXIST) {
      LogErrno("failed to create cache directory", errno);
      setfree(__path);
      return;
    }

    if (stat(__path, &st) != 0 || !S_ISDIR(st.st_mode)) {
      LogE("cache path exists but is not a directory: %s", __path);
      setfree(__path);
      return;
    }
  }

  LogI("cache enabled at: %s", __path);
}

void
cache_fini()
{
  setfree(__path);
}

i32
cache_load(struct ddcci_dev *dev)
{
  i2c_num                  entry_num = ddcci_dev_num(dev);
  struct ddcci_caps_string caps;
  i32                      rc;

  if (!__path)
    return -EPERM;

  rc = entry_check_base_edid_md(entry_num, ddcci_dev_edid_base(dev));
  if (rc < 0) {
    if (rc == -ENOENT)
      LogD("<%u> no cache entry", entry_num);
    else
      LogE("<%u> base edid md check failed", entry_num);
    return rc;
  }

  rc = entry_load_capabilities(entry_num, &caps);
  if (rc < 0) {
    LogE("<%u> failed to load capabilities", entry_num);
    return rc;
  }

  rc = ddcci_dev_consume_caps_string(dev, caps);
  if (rc < 0) {
    LogE("<%u> failed to consume loaded capabilities", entry_num);
    free(caps.data);
    return rc;
  }

  LogD("<%u> entry loaded", entry_num);
  return 0;
}

i32
cache_store(struct ddcci_dev *dev)
{
  i2c_num  entry_num = ddcci_dev_num(dev);
  char    *entry_dir;
  i32      rc;

  if (!__path)
    return -EPERM;

  entry_dir = entry_dir_path(entry_num);
  if (!entry_dir)
    return -ENOMEM;

  if (mkdir(entry_dir, 0775) != 0 && errno != EEXIST) {
    rc = -errno;
    LogErrno("<%u> failed to make entry directory", -rc, entry_num);
    free(entry_dir);
    return rc;
  }
  free(entry_dir);

  rc = entry_store_base_edid_md(entry_num, ddcci_dev_edid_base(dev));
  if (rc < 0)
    return rc;

  rc = entry_store_capabilities(entry_num, ddcci_dev_caps_string_view(dev));
  if (rc < 0)
    return rc;

  LogD("<%u> entry stored", entry_num);
  return 0;
}

i32
cache_purge(i2c_num entry_num)
{
  char *entry_dir;

  if (!__path)
    return -EPERM;

  entry_dir = entry_dir_path(entry_num);
  if (!entry_dir)
    return -ENOMEM;

  LogD("<%u> purging entry: %s...", entry_num, entry_dir);
  nftw(entry_dir, entry_purge_node, 8, FTW_DEPTH | FTW_PHYS);
  free(entry_dir);

  LogD("<%u> entry purged", entry_num);
  return 0;
}

#if 1  //>> TODO: move to vi-lib

ssize_t
read_all(i32 fd, u8 **pdata)
{
  off_t   seek_end, seek_cur;
  ssize_t size, read_rc, read_size;
  u8     *data, *read_temp;

  seek_cur = lseek(fd, 0, SEEK_CUR);
  if (seek_cur < 0)
    return -errno;

  seek_end = lseek(fd, 0, SEEK_END);
  if (seek_end < 0)
    return -errno;

  size = seek_end - seek_cur;
  if (size <= 0)
    return -ENODATA;

  if (lseek(fd, seek_cur, SEEK_SET) < 0)
    return -errno;

  data = malloc((usize)(size));
  if (!data)
    return -ENOMEM;

  read_size = 0;
  read_temp = data;
  while (read_size < size) {
    read_rc = read(fd, read_temp, (usize)(size - read_size));
    if (read_rc < 0) {
      if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
        continue;

      free(data);
      return -errno;
    }
    if (read_rc == 0)
      break; /* got EOF */

    read_size += read_rc;
    read_temp += read_rc;
  }

  *pdata = data;
  return read_size;
}

#endif //<< TODO: move to vi-lib
