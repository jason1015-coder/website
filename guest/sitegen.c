/* Press WASI guest for the site generator.
 *
 * Press passes strings as tagged press_val handles; the `press` guest ABI
 * imports copy them into guest linear memory. File calls go through the WASI
 * p1 subset lowered by rho build (fd 3 is the language sandbox).
 *
 * site_begin/site_put/site_end stream text to a file relative to the project
 * root (two directories up from $PRESS_RHO_HOME/c), so Press can emit large
 * HTML/CSS/JS documents in chunks without concatenating them in memory.
 */
static unsigned char pathbuf[2048];
static unsigned char data[131072];
static int iov[2];
static int out_fd = -1;

__attribute__((import_module("press"), import_name("press_string_read")))
extern int press_string_read(long long v, int ptr, int cap);

__attribute__((import_module("press"), import_name("press_string")))
extern long long press_string(int ptr, int len);

__attribute__((import_module("wasi_snapshot_preview1"), import_name("path_open")))
extern int wasi_path_open(int dirfd, int dirflags, int path, int path_len,
                          int oflags, long long rights_base, long long rights_inh,
                          int fdflags, int out_fd_ptr);

__attribute__((import_module("wasi_snapshot_preview1"), import_name("fd_write")))
extern int wasi_fd_write(int fd, int iovs, int iovs_len, int nwritten);

__attribute__((import_module("wasi_snapshot_preview1"), import_name("fd_read")))
extern int wasi_fd_read(int fd, int iovs, int iovs_len, int nread);

__attribute__((import_module("wasi_snapshot_preview1"), import_name("fd_close")))
extern int wasi_fd_close(int fd);

/* Return a Press number (NaN-boxed f64 bits) for an integer status. */
static long long num(double x) {
  union { double d; long long i; } u;
  u.d = x;
  return u.i;
}

static int read_val(long long v, int ptr, int cap) {
  return press_string_read(v, ptr, cap);
}

static int project_path(long long path_val) {
  int n = read_val(path_val, (int)pathbuf + 6, 2000);
  if (n < 0) return -1;
  pathbuf[0] = '.'; pathbuf[1] = '.'; pathbuf[2] = '/';
  pathbuf[3] = '.'; pathbuf[4] = '.'; pathbuf[5] = '/';
  return n + 6;
}

/* site_begin(path): open (or create) a file for streaming writes. */
long long site_begin(long long path_val) {
  if (out_fd >= 0) { wasi_fd_close(out_fd); out_fd = -1; }
  int plen = project_path(path_val);
  if (plen < 0) return num(-1);
  int fd = -1;
  int rc = wasi_path_open(3, 0, (int)pathbuf, plen, 1 | 8, 64, 0, 0, (int)&fd);
  if (rc != 0) return num(-10 - rc);
  out_fd = fd;
  return num(1);
}

/* site_put(text): append one Press string to the open output file. */
long long site_put(long long text_val) {
  if (out_fd < 0) return num(-2);
  int n = read_val(text_val, (int)data, 131000);
  if (n < 0) return num(-3);
  int written = 0;
  while (written < n) {
    iov[0] = (int)data + written;
    iov[1] = n - written;
    int nw = 0;
    int rc = wasi_fd_write(out_fd, (int)iov, 1, (int)&nw);
    if (rc != 0 || nw <= 0) return num(-20 - rc);
    written += nw;
  }
  return num(written);
}

/* site_end(): close the current output file. */
long long site_end(void) {
  if (out_fd >= 0) { wasi_fd_close(out_fd); out_fd = -1; }
  return num(0);
}

/* site_read(path): read a UTF-8 file from the sandbox, returned as a string. */
long long site_read(long long path_val) {
  int plen = read_val(path_val, (int)pathbuf, 2000);
  if (plen < 0) return press_string(0, 0);
  int fd = -1;
  int rc = wasi_path_open(3, 0, (int)pathbuf, plen, 0, 2, 0, 0, (int)&fd);
  if (rc != 0) return press_string(0, 0);
  int total = 0;
  for (;;) {
    int chunk = 4096;
    if (total + chunk > 131000) chunk = 131000 - total;
    if (chunk <= 0) break;
    iov[0] = (int)data + total;
    iov[1] = chunk;
    int nr = 0;
    rc = wasi_fd_read(fd, (int)iov, 1, (int)&nr);
    if (rc != 0 || nr <= 0) break;
    total += nr;
  }
  wasi_fd_close(fd);
  return press_string((int)data, total);
}
