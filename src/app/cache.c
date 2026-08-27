#include "cache.h"

#include "ddc/ci_dev.h"
#include "ddc/ci_dev_struct.h"

#include <vi-lib/vi-lib.h>
#include <vi-log/vi-log.h>

#include <sys/fcntl.h>
#include <sys/stat.h>
#include <dirent.h>
#include <ftw.h>

#if 1  //>> TODO: move to vi-lib

static ssize_t
read_all(int fd, u8 **pdata);

static void
hexprint(size_t src_size, u8   const src[static restrict src_size],
                          char       dst[static restrict src_size * 2]);

static int
hexscan(size_t dst_size, u8         dst[static restrict dst_size],
                         char const src[static restrict dst_size * 2]);

#endif //<< TODO: move to vi-lib

#define PROP_CAPABILITIES "capabilities"
#define PROP_BASE_EDID_MD "base-edid-md"

struct entry {
  i2c_num  num;
  char    *dir;
  char    *name;

  list_node;
};

static char              *__path;
static list(struct entry) __entries = list_init(&__entries);

static void
entry_dtor(struct entry *entry)
{
  if (!entry) return;
  free(entry->dir);
}

static void
entry_destroy(struct entry *entry)
{
  if (!entry) return;
  entry_dtor(entry);
  free(entry);
}

static int
entry_purge_node(char        const *path,
                 struct stat const *st,
                 int                flag,
                 struct FTW        *ftw)
{
  char const *name = strrchr(path, '/');
  int         rc;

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

void
entry_purge(struct entry *entry)
{
  LogD("<%u> purging entry: %s...", entry->num, entry->dir);
  nftw(entry->dir, entry_purge_node, 8, FTW_DEPTH | FTW_PHYS);
}

static int
entry_check_base_edid_md(struct entry *entry,
                         struct edid_base const *edid)
{
  char const * const prop = PROP_BASE_EDID_MD;

  char    *path;
  u8       hash[MD_DIGEST_SIZE];
  u8       read_hash[size_of(hash)];
  char     read_hash_str[size_of(hash) * 2 + 1];
  ssize_t  read_rc;
  int      rc, fd;

  path = strfmt("%s/%s", entry->dir, prop);
  if (!path)
    return -errno;

  fd = open(path, O_RDONLY);
  if (fd < 0) {
    rc = -errno;
    LogErrno("<%u> failed to open %s property", -rc, entry->num, prop);
    goto __setfree_path;
  }

  read_rc = read(fd, read_hash_str, size_of(read_hash_str));
  if (read_rc != size_of(read_hash_str)) {
    rc = -EIO;
    LogE("<%u> failed to read %s property", entry->num, prop);
    goto __close_fd;
  }
  read_hash_str[read_rc - 1] = '\0';

  rc = hexscan(size_of(read_hash), read_hash, read_hash_str);
  if (rc < 0) {
    LogE("<%u> %s property is malformed", entry->num, prop);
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

static int
entry_store_base_edid_md(struct entry *entry,
                         struct edid_base const *edid)
{
  char const * const prop = PROP_BASE_EDID_MD;

  char    *path;
  u8       hash[MD_DIGEST_SIZE];
  char     hash_str[size_of(hash) * 2 + 1];
  int      rc, fd;
  ssize_t  wrc;

  path = strfmt("%s/%s", entry->dir, prop);
  if (!path)
    return -errno;

  fd = open(path, O_CREAT|O_WRONLY|O_TRUNC, 0664);
  if (fd < 0) {
    rc = -errno;
    LogErrno("<%u> failed to open %s property", -rc, entry->num, prop);
    goto __setfree_path;
  }

  md5_hash(hash, edid, size_of(*edid));
  hexprint(size_of(hash), hash, hash_str);
  hash_str[size_of(hash_str) - 1] = '\n';

  wrc = write(fd, hash_str, size_of(hash_str));
  if (wrc < 0 || (size_t)(wrc) != size_of(hash_str)) {
    rc = (wrc < 0) ? -errno : -EIO;
    LogErrno("<%u> failed to write %s property", -rc, entry->num, prop);
    goto __close_fd;
  }

  rc = 0;
__close_fd:
  close(fd);
__setfree_path:
  setfree(path);
  return rc;
}

static int
entry_load_capabilities(struct entry *entry,
                        struct ddcci_caps_string *caps)
{
  char const * const prop = PROP_CAPABILITIES;

  char    *path;
  u8      *read_data;
  ssize_t  read_size;
  int      rc, fd;

  path = strfmt("%s/%s", entry->dir, prop);
  if (!path)
    return -errno;

  fd = open(path, O_RDONLY);
  if (fd < 0) {
    rc = -errno;
    LogErrno("<%u> failed to open %s property", -rc, entry->num, prop);
    goto __setfree_path;
  }

  read_size = read_all(fd, &read_data);
  if (read_size < 0) {
    rc = read_size;
    LogErrno("<%u> failed to read %s property", -rc, entry->num, prop);
    goto __close_fd;
  }

  read_data[read_size - 1] = '\0';
  caps->data = (char *)(read_data);
  caps->size = (size_t)(read_size);

  rc = 0;
__close_fd:
  close(fd);
__setfree_path:
  setfree(path);
  return rc;
}

static int
entry_store_capabilities(struct entry *entry, struct string_view caps)
{
  char const * const prop = PROP_CAPABILITIES;

  char    *path;
  int      rc, fd;
  ssize_t  wrc;

  path = strfmt("%s/%s", entry->dir, prop);
  if (!path)
    return -errno;

  fd = open(path, O_CREAT|O_WRONLY|O_TRUNC, 0664);
  if (fd < 0) {
    rc = -errno;
    LogErrno("<%u> failed to open %s property", -rc, entry->num, prop);
    goto __setfree_path;
  }

  wrc = write(fd, caps.data, caps.size);
  if (wrc < 0 || (size_t)(wrc) != caps.size) {
    rc = (wrc < 0) ? -errno : -EIO;
    LogErrno("<%u> failed to write %s property", -rc, entry->num, prop);
    goto __close_fd;
  }
  wrc = write(fd, char2s('\n'), 1);
  if (wrc < 0 || (size_t)(wrc) != 1) {
    rc = (wrc < 0) ? -errno : -EIO;
    LogErrno("<%u> failed to write %s property terminator", -rc, entry->num, prop);
    goto __close_fd;
  }

  rc = 0;
__close_fd:
  close(fd);
__setfree_path:
  setfree(path);
  return rc;
}

static struct entry *
cache_find(i2c_num num)
{
  struct entry *entry;
  list_for_each(next, entry, &__entries)
    if (entry->num == num)
      break;

  return entry;
}

void
cache_init(char const *prefix)
{
  DIR           *dir;
  struct dirent *dirent;
  i2c_num        entry_num;
  char          *entry_dir;

  if (strempty(prefix))
    return;

  __path = strfmt("%s/vi-ddcci-cache", prefix);
  if (!__path)
    return;

  dir = opendir(__path);
  if (!dir) {
    if (mkdir(__path, 0775) != 0) {
      LogErrno("failed to create directory", errno);
      setfree(__path);
      return;
    }

    dir = opendir(__path);
    if (!dir) {
      LogErrno("failed to open created directory", errno);
      setfree(__path);
      return;
    }
  }
  LogD("path: %s", __path);

  while ((dirent = readdir(dir))) {
    if (dirent->d_type != DT_DIR)
      continue;

    if (sscanf(dirent->d_name, "i2c-%hu", &entry_num) != 1)
      continue;

    entry_dir = strfmt("%s/%s", __path, dirent->d_name);
    if (!entry_dir)
      break;

    list_emplace_prev(&__entries,
      .num  = entry_num,
      .dir  = entry_dir,
      .name = strrchr(entry_dir, '/') + 1);
  }

#ifndef NDEBUG
  if (!list_empty(&__entries)) {
    struct entry *entry;
    LogD("discovered entries:");
    list_for_each(next, entry, &__entries)
      LogD("  %s", entry->dir);
  }
#endif

  closedir(dir);
}

void
cache_fini()
{
  list_dtor_custom(&__entries, entry_dtor);
  setfree(__path);
}

int
cache_load(struct ddcci_dev *dev)
{
  i2c_num                   entry_num = ddcci_dev_num(dev);
  struct entry             *entry;
  struct ddcci_caps_string  caps;
  int                       rc;

  if (!__path)
    return -EPERM;

  entry = cache_find(entry_num);
  if (!entry) {
    LogW("<%u> no entry", entry_num);
    return -ENOENT;
  }

  rc = entry_check_base_edid_md(entry, ddcci_dev_edid_base(dev));
  if (rc < 0) {
    LogE("<%u> base edid md check failed", entry_num);
    return rc;
  }

  rc = entry_load_capabilities(entry, &caps);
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

int
cache_store(struct ddcci_dev *dev)
{
  i2c_num       entry_num = ddcci_dev_num(dev);
  struct entry *entry;
  int           rc;

  if (!__path)
    return -EPERM;

  entry = cache_find(entry_num);
  if (!entry) {
    char *entry_dir = strfmt("%s/i2c-%u", __path, entry_num);
    int   rc;

    if (mkdir(entry_dir, 0775) != 0) {
      rc = -errno;
      LogErrno("<%u> failed to make entry directory", -rc,
                   entry_num);
      free(entry_dir);
      return rc;
    }

    entry = list_emplace_prev(&__entries,
      .num  = entry_num,
      .dir  = entry_dir,
      .name = strrchr(entry_dir, '/') + 1);

    LogD("<%u> created entry directory: %s", entry_num, entry_dir);
  }

  rc = entry_store_base_edid_md(entry, ddcci_dev_edid_base(dev));
  if (rc < 0)
    return rc;

  rc = entry_store_capabilities(entry, ddcci_dev_caps_string_view(dev));
  if (rc < 0)
    return rc;

  LogD("<%u> entry stored", entry_num);
  return 0;
}

int
cache_purge(i2c_num dev_num)
{
  struct entry *entry;

  if (!__path)
    return -EPERM;

  entry = cache_find(dev_num);
  if (!entry)
    return 0;

  list_remove(&__entries, entry);
  entry_purge(entry);
  entry_destroy(entry);
  free(entry);
  return 0;
}

#if 1  //>> TODO: move to vi-lib

ssize_t
read_all(int fd, u8 **pdata)
{
  off_t   seek_end, seek_cur;
  ssize_t size, read_rc, read_size;
  u8     *data, *read_temp;

  seek_cur = lseek(fd, 0, SEEK_CUR);
  seek_end = lseek(fd, 0, SEEK_END);
  size = seek_end - seek_cur;
  lseek(fd, seek_cur, SEEK_SET);

  data = malloc(size);
  if (!data)
    return -ENOMEM;

  read_size = 0;
  read_temp = data;
  do {
    read_rc = read(fd, read_temp, size);
    if (read_rc < 0) {
      read_rc = -errno;
      if (read_rc == -EAGAIN
       || read_rc == -EWOULDBLOCK)
        continue;
      break;
    }
    if (read_rc == 0)
      break; /* got EOF */

    read_size += read_rc;
    if (read_size > size) {
      read_rc = -EMSGSIZE;
      break;
    }
    if (read_size == size)
      break; /* got all */

    read_temp += read_rc;
  } while (true);

  if (read_rc < 0) {
    free(data);
    return read_rc;
  }

  *pdata = data;
  return size;
}

void
hexprint(size_t src_size, u8   const src[static restrict src_size],
                          char       dst[static restrict src_size * 2])
{
  char const  __0x[16] __nonstring = "0123456789abcdef";
  u8   const *s = src;
  u8   const *e = src + src_size;
  char       *d = dst;

  do {
    *d++ = __0x[(*s >> 4) & 0x0f];
    *d++ = __0x[(*s >> 0) & 0x0f];
  } while (++s < e);
}

static u8
hexbits(char const c)
{
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return neg1_v(u8);
}

int
hexscan(size_t dst_size, u8         dst[static restrict dst_size],
                         char const src[static restrict dst_size * 2])
{
  char const *s = src;
  char const *e = src + (dst_size * 2);
  u8          tmp[dst_size];
  u8         *t = tmp;
  u8          hi, lo;

  do {
    if ((hi = hexbits(*s++)) == neg1_v(u8)
     || (lo = hexbits(*s++)) == neg1_v(u8))
      return -EINVAL;

    *t++ = (hi << 4)
         | (lo << 0);
  } while (s < e);

  memcpy(dst, tmp, dst_size);
  return 0;
}

#endif //<< TODO: move to vi-lib
