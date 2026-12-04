#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <linux/kd.h>
#include <linux/reboot.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/sysmacros.h>
#include <time.h>
#include <unistd.h>

#include "xz/xz.h"

/* =========================================================================
 * Minimal recursive rm -rf, mkdir -p, module loader
 * ========================================================================= */

static void rm_rf(const char *path) {
    struct stat st;
    if (lstat(path, &st) < 0) return;
    if (S_ISDIR(st.st_mode)) {
        DIR *d = opendir(path);
        if (d) {
            struct dirent *de;
            char child[PATH_MAX];
            while ((de = readdir(d)) != NULL) {
                if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
                    continue;
                int n = snprintf(child, sizeof(child), "%s/%s", path, de->d_name);
                if (n > 0 && (size_t)n < sizeof(child))
                    rm_rf(child);
            }
            closedir(d);
        }
        rmdir(path);
    } else {
        unlink(path);
    }
}

static void mkdir_p(const char *dir, mode_t mode) {
    char tmp[PATH_MAX];
    size_t len = strlen(dir);
    if (len == 0 || len >= sizeof(tmp)) return;
    memcpy(tmp, dir, len + 1);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, mode);
}

static void ensure_parent_dir(const char *path) {
    const char *slash = strrchr(path, '/');
    if (!slash || slash == path) return;
    char dir[PATH_MAX];
    size_t len = (size_t)(slash - path);
    if (len >= sizeof(dir)) return;
    memcpy(dir, path, len);
    dir[len] = '\0';
    mkdir_p(dir, 0755);
}

static void load_module(const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return;
    syscall(SYS_finit_module, fd, "", 0);
    close(fd);
}

/* =========================================================================
 * Streaming XZ + CPIO newc (070701 / 070702) extractor
 * ========================================================================= */

enum cpio_state {
    CS_HDR,
    CS_NAME,
    CS_NAME_PAD,
    CS_DATA,
    CS_DATA_PAD,
    CS_DONE
};

typedef struct {
    const char *dest_root;
    enum cpio_state st;
    uint8_t hdr[110];
    size_t hdr_pos;

    uint32_t mode;
    uint32_t filesize;
    uint32_t rdev_maj;
    uint32_t rdev_min;
    uint32_t namesize;

    char name_buf[PATH_MAX];
    size_t name_pos;
    size_t pad_rem;

    char full_path[PATH_MAX];
    int out_fd;
    char link_buf[PATH_MAX];
    size_t data_pos;
    int is_link;
    int skip_entry;
    int err;
} CpioParser;

static uint32_t parse_hex8(const uint8_t *p) {
    uint32_t v = 0;
    for (int i = 0; i < 8; i++) {
        uint8_t c = p[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') v |= (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= (uint32_t)(c - 'A' + 10);
    }
    return v;
}

static int write_all(int fd, const uint8_t *buf, size_t len) {
    while (len > 0) {
        ssize_t w = write(fd, buf, len);
        if (w <= 0) {
            if (w < 0 && errno == EINTR) continue;
            return -1;
        }
        buf += w;
        len -= (size_t)w;
    }
    return 0;
}

static void cpio_begin_entry(CpioParser *cp) {
    cp->out_fd = -1;
    cp->is_link = 0;
    cp->skip_entry = 0;
    cp->data_pos = 0;

    /* Ensure NUL termination */
    if (cp->namesize > 0 && cp->namesize <= sizeof(cp->name_buf))
        cp->name_buf[cp->namesize - 1] = '\0';
    else
        cp->name_buf[sizeof(cp->name_buf) - 1] = '\0';

    if (strcmp(cp->name_buf, "TRAILER!!!") == 0) {
        cp->st = CS_DONE;
        return;
    }

    const char *rel = cp->name_buf;
    while (rel[0] == '.' && rel[1] == '/') rel += 2;
    while (rel[0] == '/') rel++;

    if (rel[0] == '\0' || strcmp(rel, ".") == 0) {
        cp->skip_entry = 1;
        return;
    }

    if (strcmp(cp->dest_root, "/") == 0)
        snprintf(cp->full_path, sizeof(cp->full_path), "/%s", rel);
    else
        snprintf(cp->full_path, sizeof(cp->full_path), "%s/%s", cp->dest_root, rel);

    mode_t ftype = cp->mode & S_IFMT;
    mode_t perms = cp->mode & 07777;

    if (ftype == S_IFDIR) {
        mkdir_p(cp->full_path, perms);
        chmod(cp->full_path, perms);
        cp->skip_entry = 1;
    } else if (ftype == S_IFREG) {
        ensure_parent_dir(cp->full_path);
        unlink(cp->full_path);
        cp->out_fd = open(cp->full_path, O_WRONLY | O_CREAT | O_TRUNC, perms & 0777);
        if (cp->out_fd < 0) cp->err = -1;
    } else if (ftype == S_IFLNK) {
        ensure_parent_dir(cp->full_path);
        unlink(cp->full_path);
        cp->is_link = 1;
    } else if (ftype == S_IFCHR || ftype == S_IFBLK || ftype == S_IFIFO) {
        ensure_parent_dir(cp->full_path);
        unlink(cp->full_path);
        mknod(cp->full_path, cp->mode, makedev(cp->rdev_maj, cp->rdev_min));
        chmod(cp->full_path, perms);
        cp->skip_entry = 1;
    } else {
        cp->skip_entry = 1;
    }
}

static void cpio_finish_entry(CpioParser *cp) {
    if (cp->out_fd >= 0) {
        fchmod(cp->out_fd, cp->mode & 07777);
        close(cp->out_fd);
        cp->out_fd = -1;
    }
    if (cp->is_link) {
        size_t l = cp->data_pos < sizeof(cp->link_buf) - 1 ? cp->data_pos : sizeof(cp->link_buf) - 1;
        cp->link_buf[l] = '\0';
        if (symlink(cp->link_buf, cp->full_path) < 0)
            cp->err = -1;
        cp->is_link = 0;
    }
}

static int cpio_feed(CpioParser *cp, const uint8_t *buf, size_t len) {
    size_t off = 0;
    while (off < len && cp->st != CS_DONE && cp->err == 0) {
        switch (cp->st) {
        case CS_HDR: {
            size_t need = 110 - cp->hdr_pos;
            size_t take = (len - off < need) ? (len - off) : need;
            memcpy(cp->hdr + cp->hdr_pos, buf + off, take);
            cp->hdr_pos += take;
            off += take;
            if (cp->hdr_pos == 110) {
                if (memcmp(cp->hdr, "070701", 6) != 0 && memcmp(cp->hdr, "070702", 6) != 0) {
                    cp->err = -2;
                    return -1;
                }
                cp->mode     = parse_hex8(cp->hdr + 14);
                cp->filesize = parse_hex8(cp->hdr + 54);
                cp->rdev_maj = parse_hex8(cp->hdr + 78);
                cp->rdev_min = parse_hex8(cp->hdr + 86);
                cp->namesize = parse_hex8(cp->hdr + 94);
                if (cp->namesize == 0 || cp->namesize >= sizeof(cp->name_buf)) {
                    cp->err = -3;
                    return -1;
                }
                cp->name_pos = 0;
                cp->st = CS_NAME;
            }
            break;
        }
        case CS_NAME: {
            size_t need = cp->namesize - cp->name_pos;
            size_t take = (len - off < need) ? (len - off) : need;
            memcpy(cp->name_buf + cp->name_pos, buf + off, take);
            cp->name_pos += take;
            off += take;
            if (cp->name_pos == cp->namesize) {
                cpio_begin_entry(cp);
                if (cp->st == CS_DONE) break;
                cp->pad_rem = (4 - ((110 + cp->namesize) & 3)) & 3;
                cp->st = cp->pad_rem ? CS_NAME_PAD : (cp->filesize ? CS_DATA : CS_HDR);
                if (cp->st == CS_HDR) {
                    cpio_finish_entry(cp);
                    cp->hdr_pos = 0;
                }
            }
            break;
        }
        case CS_NAME_PAD: {
            size_t take = (len - off < cp->pad_rem) ? (len - off) : cp->pad_rem;
            cp->pad_rem -= take;
            off += take;
            if (cp->pad_rem == 0) {
                if (cp->filesize > 0) {
                    cp->st = CS_DATA;
                } else {
                    cpio_finish_entry(cp);
                    cp->hdr_pos = 0;
                    cp->st = CS_HDR;
                }
            }
            break;
        }
        case CS_DATA: {
            size_t need = cp->filesize - cp->data_pos;
            size_t take = (len - off < need) ? (len - off) : need;
            if (!cp->skip_entry) {
                if (cp->out_fd >= 0) {
                    if (write_all(cp->out_fd, buf + off, take) < 0) cp->err = -4;
                } else if (cp->is_link) {
                    if (cp->data_pos + take < sizeof(cp->link_buf))
                        memcpy(cp->link_buf + cp->data_pos, buf + off, take);
                }
            }
            cp->data_pos += take;
            off += take;
            if (cp->data_pos == cp->filesize) {
                cpio_finish_entry(cp);
                cp->pad_rem = (4 - (cp->filesize & 3)) & 3;
                if (cp->pad_rem) {
                    cp->st = CS_DATA_PAD;
                } else {
                    cp->hdr_pos = 0;
                    cp->st = CS_HDR;
                }
            }
            break;
        }
        case CS_DATA_PAD: {
            size_t take = (len - off < cp->pad_rem) ? (len - off) : cp->pad_rem;
            cp->pad_rem -= take;
            off += take;
            if (cp->pad_rem == 0) {
                cp->hdr_pos = 0;
                cp->st = CS_HDR;
            }
            break;
        }
        case CS_DONE:
            break;
        }
    }
    return cp->err;
}

static int extract_cpio_xz(const char *xz_path, const char *dest_root) {
    int fd = open(xz_path, O_RDONLY);
    if (fd < 0) return -1;

    xz_crc32_init();
    struct xz_dec *dec = xz_dec_init(XZ_DYNALLOC, 64 * 1024 * 1024);
    if (!dec) {
        close(fd);
        return -2;
    }

    static uint8_t in_buf[65536];
    static uint8_t out_buf[65536];

    struct xz_buf b;
    memset(&b, 0, sizeof(b));
    b.in = in_buf;
    b.out = out_buf;
    b.out_size = sizeof(out_buf);

    CpioParser cp;
    memset(&cp, 0, sizeof(cp));
    cp.dest_root = dest_root;
    cp.st = CS_HDR;
    cp.out_fd = -1;

    mode_t old_mask = umask(0);
    int rc = 0;
    int eof = 0;

    while (1) {
        if (b.in_pos == b.in_size && !eof) {
            ssize_t r = read(fd, in_buf, sizeof(in_buf));
            if (r < 0) {
                if (errno == EINTR) continue;
                rc = -3;
                break;
            }
            b.in_pos = 0;
            b.in_size = (size_t)r;
            if (r == 0) eof = 1;
        }

        b.out_pos = 0;
        enum xz_ret ret = xz_dec_run(dec, &b);

        if (b.out_pos > 0) {
            if (cpio_feed(&cp, out_buf, b.out_pos) < 0) {
                rc = -4;
                break;
            }
        }

        if (ret == XZ_STREAM_END) {
            break;
        } else if (ret != XZ_OK && ret != XZ_UNSUPPORTED_CHECK) {
            rc = -(100 + (int)ret);
            break;
        }
    }

    if (cp.out_fd >= 0) close(cp.out_fd);
    umask(old_mask);
    xz_dec_end(dec);
    close(fd);
    return rc;
}

/* =========================================================================
 * Framebuffer Boot Menu
 * ========================================================================= */

static const uint8_t font8x8[95][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00}, /* '!' */
    {0x36,0x36,0x00,0x00,0x00,0x00,0x00,0x00}, /* '"' */
    {0x36,0x36,0x7F,0x36,0x7F,0x36,0x36,0x00}, /* '#' */
    {0x0C,0x3E,0x03,0x1E,0x30,0x1F,0x0C,0x00}, /* '$' */
    {0x00,0x63,0x33,0x18,0x0C,0x66,0x63,0x00}, /* '%' */
    {0x1C,0x36,0x1C,0x6E,0x3B,0x33,0x6E,0x00}, /* '&' */
    {0x06,0x06,0x03,0x00,0x00,0x00,0x00,0x00}, /* ''' */
    {0x18,0x0C,0x06,0x06,0x06,0x0C,0x18,0x00}, /* '(' */
    {0x06,0x0C,0x18,0x18,0x18,0x0C,0x06,0x00}, /* ')' */
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00}, /* '*' */
    {0x00,0x0C,0x0C,0x3F,0x0C,0x0C,0x00,0x00}, /* '+' */
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x06}, /* ',' */
    {0x00,0x00,0x00,0x3F,0x00,0x00,0x00,0x00}, /* '-' */
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x00}, /* '.' */
    {0x60,0x30,0x18,0x0C,0x06,0x03,0x01,0x00}, /* '/' */
    {0x3E,0x63,0x73,0x7B,0x6F,0x67,0x3E,0x00}, /* '0' */
    {0x0C,0x0E,0x0C,0x0C,0x0C,0x0C,0x3F,0x00}, /* '1' */
    {0x1E,0x33,0x30,0x1C,0x06,0x33,0x3F,0x00}, /* '2' */
    {0x1E,0x33,0x30,0x1C,0x30,0x33,0x1E,0x00}, /* '3' */
    {0x38,0x3C,0x36,0x33,0x7F,0x30,0x78,0x00}, /* '4' */
    {0x3F,0x03,0x1F,0x30,0x30,0x33,0x1E,0x00}, /* '5' */
    {0x1C,0x06,0x03,0x1F,0x33,0x33,0x1E,0x00}, /* '6' */
    {0x3F,0x33,0x30,0x18,0x0C,0x0C,0x0C,0x00}, /* '7' */
    {0x1E,0x33,0x33,0x1E,0x33,0x33,0x1E,0x00}, /* '8' */
    {0x1E,0x33,0x33,0x3E,0x30,0x18,0x0E,0x00}, /* '9' */
    {0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x00}, /* ':' */
    {0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x06}, /* ';' */
    {0x18,0x0C,0x06,0x03,0x06,0x0C,0x18,0x00}, /* '<' */
    {0x00,0x00,0x3F,0x00,0x00,0x3F,0x00,0x00}, /* '=' */
    {0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0x00}, /* '>' */
    {0x1E,0x33,0x30,0x18,0x0C,0x00,0x0C,0x00}, /* '?' */
    {0x3E,0x63,0x7B,0x7B,0x7B,0x03,0x1E,0x00}, /* '@' */
    {0x0C,0x1E,0x33,0x33,0x3F,0x33,0x33,0x00}, /* 'A' */
    {0x3F,0x66,0x66,0x3E,0x66,0x66,0x3F,0x00}, /* 'B' */
    {0x3C,0x66,0x03,0x03,0x03,0x66,0x3C,0x00}, /* 'C' */
    {0x1F,0x36,0x66,0x66,0x66,0x36,0x1F,0x00}, /* 'D' */
    {0x7F,0x46,0x16,0x1E,0x16,0x46,0x7F,0x00}, /* 'E' */
    {0x7F,0x46,0x16,0x1E,0x16,0x06,0x0F,0x00}, /* 'F' */
    {0x3C,0x66,0x03,0x03,0x73,0x66,0x7C,0x00}, /* 'G' */
    {0x33,0x33,0x33,0x3F,0x33,0x33,0x33,0x00}, /* 'H' */
    {0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, /* 'I' */
    {0x78,0x30,0x30,0x30,0x33,0x33,0x1E,0x00}, /* 'J' */
    {0x67,0x66,0x36,0x1E,0x36,0x66,0x67,0x00}, /* 'K' */
    {0x0F,0x06,0x06,0x06,0x46,0x66,0x7F,0x00}, /* 'L' */
    {0x63,0x77,0x7F,0x7F,0x6B,0x63,0x63,0x00}, /* 'M' */
    {0x63,0x67,0x6F,0x7B,0x73,0x63,0x63,0x00}, /* 'N' */
    {0x1C,0x36,0x63,0x63,0x63,0x36,0x1C,0x00}, /* 'O' */
    {0x3F,0x66,0x66,0x3E,0x06,0x06,0x0F,0x00}, /* 'P' */
    {0x1E,0x33,0x33,0x33,0x3B,0x1E,0x38,0x00}, /* 'Q' */
    {0x3F,0x66,0x66,0x3E,0x36,0x66,0x67,0x00}, /* 'R' */
    {0x1E,0x33,0x07,0x0E,0x38,0x33,0x1E,0x00}, /* 'S' */
    {0x3F,0x2D,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, /* 'T' */
    {0x33,0x33,0x33,0x33,0x33,0x33,0x3F,0x00}, /* 'U' */
    {0x33,0x33,0x33,0x33,0x33,0x1E,0x0C,0x00}, /* 'V' */
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, /* 'W' */
    {0x63,0x63,0x36,0x1C,0x1C,0x36,0x63,0x00}, /* 'X' */
    {0x33,0x33,0x33,0x1E,0x0C,0x0C,0x1E,0x00}, /* 'Y' */
    {0x7F,0x63,0x31,0x18,0x4C,0x66,0x7F,0x00}, /* 'Z' */
    {0x1E,0x06,0x06,0x06,0x06,0x06,0x1E,0x00}, /* '[' */
    {0x03,0x06,0x0C,0x18,0x30,0x60,0x40,0x00}, /* '\' */
    {0x1E,0x18,0x18,0x18,0x18,0x18,0x1E,0x00}, /* ']' */
    {0x08,0x1C,0x36,0x63,0x00,0x00,0x00,0x00}, /* '^' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF}, /* '_' */
    {0x0C,0x0C,0x18,0x00,0x00,0x00,0x00,0x00}, /* '`' */
    {0x00,0x00,0x1E,0x30,0x3E,0x33,0x6E,0x00}, /* 'a' */
    {0x07,0x06,0x06,0x3E,0x66,0x66,0x3B,0x00}, /* 'b' */
    {0x00,0x00,0x1E,0x33,0x03,0x33,0x1E,0x00}, /* 'c' */
    {0x38,0x30,0x30,0x3E,0x33,0x33,0x6E,0x00}, /* 'd' */
    {0x00,0x00,0x1E,0x33,0x3F,0x03,0x1E,0x00}, /* 'e' */
    {0x1C,0x36,0x06,0x0F,0x06,0x06,0x0F,0x00}, /* 'f' */
    {0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x1F}, /* 'g' */
    {0x07,0x06,0x36,0x6E,0x66,0x66,0x67,0x00}, /* 'h' */
    {0x0C,0x00,0x0E,0x0C,0x0C,0x0C,0x1E,0x00}, /* 'i' */
    {0x30,0x00,0x30,0x30,0x30,0x33,0x33,0x1E}, /* 'j' */
    {0x07,0x06,0x66,0x36,0x1E,0x36,0x67,0x00}, /* 'k' */
    {0x0E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, /* 'l' */
    {0x00,0x00,0x33,0x7F,0x7F,0x6B,0x63,0x00}, /* 'm' */
    {0x00,0x00,0x1F,0x33,0x33,0x33,0x33,0x00}, /* 'n' */
    {0x00,0x00,0x1E,0x33,0x33,0x33,0x1E,0x00}, /* 'o' */
    {0x00,0x00,0x3B,0x66,0x66,0x3E,0x06,0x0F}, /* 'p' */
    {0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x78}, /* 'q' */
    {0x00,0x00,0x3B,0x6E,0x66,0x06,0x0F,0x00}, /* 'r' */
    {0x00,0x00,0x3E,0x03,0x1E,0x30,0x1F,0x00}, /* 's' */
    {0x08,0x0C,0x3E,0x0C,0x0C,0x2C,0x18,0x00}, /* 't' */
    {0x00,0x00,0x33,0x33,0x33,0x33,0x6E,0x00}, /* 'u' */
    {0x00,0x00,0x33,0x33,0x33,0x1E,0x0C,0x00}, /* 'v' */
    {0x00,0x00,0x63,0x6B,0x7F,0x7F,0x36,0x00}, /* 'w' */
    {0x00,0x00,0x63,0x36,0x1C,0x36,0x63,0x00}, /* 'x' */
    {0x00,0x00,0x33,0x33,0x33,0x3E,0x30,0x1F}, /* 'y' */
    {0x00,0x00,0x3F,0x19,0x0C,0x26,0x3F,0x00}, /* 'z' */
    {0x38,0x0C,0x0C,0x07,0x0C,0x0C,0x38,0x00}, /* '{' */
    {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00}, /* '|' */
    {0x07,0x0C,0x0C,0x38,0x0C,0x0C,0x07,0x00}, /* '}' */
    {0x6E,0x3B,0x00,0x00,0x00,0x00,0x00,0x00}, /* '~' */
};

typedef struct {
    int fd;
    uint8_t *fb_map;
    uint8_t *backbuf;
    size_t map_len;
    size_t frame_bytes;
    uint32_t w, h;
    uint32_t stride;
    uint32_t bpp;
    uint32_t r_off, r_len;
    uint32_t g_off, g_len;
    uint32_t b_off, b_len;
} FB;

static uint32_t pack_rgb(const FB *fb, uint32_t rgb) {
    uint32_t r = (rgb >> 16) & 0xFF;
    uint32_t g = (rgb >> 8) & 0xFF;
    uint32_t b = rgb & 0xFF;
    if (fb->bpp == 16) {
        r >>= (8 - fb->r_len);
        g >>= (8 - fb->g_len);
        b >>= (8 - fb->b_len);
        return (r << fb->r_off) | (g << fb->g_off) | (b << fb->b_off);
    }
    return (0xFFu << 24) | (r << fb->r_off) | (g << fb->g_off) | (b << fb->b_off);
}

static void fb_fill_rect(FB *fb, int x, int y, int w, int h, uint32_t rgb) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > (int)fb->w) w = (int)fb->w - x;
    if (y + h > (int)fb->h) h = (int)fb->h - y;
    if (w <= 0 || h <= 0) return;

    uint32_t px = pack_rgb(fb, rgb);
    if (fb->bpp == 32) {
        for (int row = y; row < y + h; row++) {
            uint32_t *p = (uint32_t *)(fb->backbuf + (size_t)row * fb->stride) + x;
            for (int col = 0; col < w; col++) p[col] = px;
        }
    } else if (fb->bpp == 16) {
        uint16_t px16 = (uint16_t)px;
        for (int row = y; row < y + h; row++) {
            uint16_t *p = (uint16_t *)(fb->backbuf + (size_t)row * fb->stride) + x;
            for (int col = 0; col < w; col++) p[col] = px16;
        }
    }
}

static void fb_draw_border(FB *fb, int x, int y, int w, int h, int t, uint32_t rgb) {
    fb_fill_rect(fb, x, y, w, t, rgb);
    fb_fill_rect(fb, x, y + h - t, w, t, rgb);
    fb_fill_rect(fb, x, y, t, h, rgb);
    fb_fill_rect(fb, x + w - t, y, t, h, rgb);
}

static void fb_draw_char_xy(FB *fb, int x, int y, char c, int sx, int sy, uint32_t rgb) {
    if (c < 0x20 || c > 0x7E) c = ' ';
    const uint8_t *glyph = font8x8[(unsigned char)c - 0x20];
    uint32_t px = pack_rgb(fb, rgb);
    for (int gy = 0; gy < 8; gy++) {
        uint8_t bits = glyph[gy];
        if (!bits) continue;
        for (int gx = 0; gx < 8; gx++) {
            if (bits & (1u << gx)) {
                int rx = x + gx * sx;
                int ry = y + gy * sy;
                for (int dy = 0; dy < sy; dy++) {
                    int py = ry + dy;
                    if (py < 0 || py >= (int)fb->h) continue;
                    if (fb->bpp == 32) {
                        uint32_t *row = (uint32_t *)(fb->backbuf + (size_t)py * fb->stride);
                        for (int dx = 0; dx < sx; dx++) {
                            int px_x = rx + dx;
                            if (px_x >= 0 && px_x < (int)fb->w) row[px_x] = px;
                        }
                    } else if (fb->bpp == 16) {
                        uint16_t *row = (uint16_t *)(fb->backbuf + (size_t)py * fb->stride);
                        for (int dx = 0; dx < sx; dx++) {
                            int px_x = rx + dx;
                            if (px_x >= 0 && px_x < (int)fb->w) row[px_x] = (uint16_t)px;
                        }
                    }
                }
            }
        }
    }
}

static void fb_draw_text_xy(FB *fb, int x, int y, const char *s, int sx, int sy, uint32_t rgb) {
    int adv = 8 * sx;
    while (*s) {
        fb_draw_char_xy(fb, x, y, *s++, sx, sy, rgb);
        x += adv;
    }
}

static void fb_draw_text_centered_xy(FB *fb, int y, const char *s, int sx, int sy, uint32_t rgb) {
    int tw = (int)strlen(s) * 8 * sx;
    int x = ((int)fb->w - tw) / 2;
    fb_draw_text_xy(fb, x, y, s, sx, sy, rgb);
}

static void fb_present(FB *fb) {
    memcpy(fb->fb_map, fb->backbuf, fb->frame_bytes);
}

static int fb_init(FB *fb) {
    memset(fb, 0, sizeof(*fb));
    fb->fd = open("/dev/fb0", O_RDWR);
    if (fb->fd < 0) return -1;
    struct fb_var_screeninfo v;
    struct fb_fix_screeninfo f;
    if (ioctl(fb->fd, FBIOGET_VSCREENINFO, &v) < 0 || ioctl(fb->fd, FBIOGET_FSCREENINFO, &f) < 0) {
        close(fb->fd);
        return -1;
    }
    fb->w = v.xres;
    fb->h = v.yres;
    fb->bpp = v.bits_per_pixel;
    fb->stride = f.line_length ? f.line_length : (fb->w * (fb->bpp / 8));
    fb->r_off = v.red.offset;   fb->r_len = v.red.length;
    fb->g_off = v.green.offset; fb->g_len = v.green.length;
    fb->b_off = v.blue.offset;  fb->b_len = v.blue.length;
    fb->frame_bytes = (size_t)fb->stride * (size_t)fb->h;
    fb->map_len = f.smem_len ? f.smem_len : fb->frame_bytes;
    if (fb->map_len < fb->frame_bytes) fb->map_len = fb->frame_bytes;

    fb->fb_map = (uint8_t *)mmap(NULL, fb->map_len, PROT_READ | PROT_WRITE, MAP_SHARED, fb->fd, 0);
    if (fb->fb_map == MAP_FAILED) {
        close(fb->fd);
        return -1;
    }
    fb->backbuf = (uint8_t *)malloc(fb->frame_bytes);
    if (!fb->backbuf) {
        munmap(fb->fb_map, fb->map_len);
        close(fb->fd);
        return -1;
    }
    return 0;
}

static void fb_close(FB *fb) {
    if (fb->backbuf) free(fb->backbuf);
    if (fb->fb_map && fb->fb_map != MAP_FAILED) munmap(fb->fb_map, fb->map_len);
    if (fb->fd >= 0) close(fb->fd);
}

typedef struct {
    const char *title;
    int choice_id;
} MenuItem;

static const MenuItem menu_items[] = {
    { "Ubuntu Touch 24.04 (Noble)", 10 },
    { "Android (HyperOS)",          11 },
    { "OrangeFox Recovery",         12 },
    { "Reboot to Fastboot",         13 },
    { "System shutdown",            14 },
};
#define NUM_ITEMS ((int)(sizeof(menu_items) / sizeof(menu_items[0])))

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void render_menu(FB *fb, int sel, int countdown_active, int secs_left, const char *status_msg) {
    /* Classic PC GNU GRUB monochrome VGA palette */
    const uint32_t bg     = 0x000000;
    const uint32_t fg     = 0xC8C8C8;
    const uint32_t border = 0xB8B8B8;
    const uint32_t hi_bg  = 0xD4D4D4;
    const uint32_t hi_fg  = 0x000000;

    fb_fill_rect(fb, 0, 0, (int)fb->w, (int)fb->h, bg);

    int sx = (fb->w >= 900) ? 3 : 2;
    int sy = (fb->w >= 900) ? 5 : 3;
    int fsx = (fb->w >= 900) ? 2 : 1;
    int fsy = (fb->w >= 900) ? 4 : 2;

    int margin_x = (int)fb->w / 24;
    int box_w = (int)fb->w - margin_x * 2;

    /* Classic GNU GRUB header */
    int hdr_y = (int)fb->h / 10;
    fb_draw_text_centered_xy(fb, hdr_y, "GNU GRUB  version 2.12", sx, sy, fg);

    /* Classic spacious single-line GRUB frame */
    int box_y = hdr_y + 8 * sy + 44;
    int box_h = (int)fb->h * 52 / 100;
    int bthick = (fb->w >= 900) ? 3 : 2;
    fb_draw_border(fb, margin_x, box_y, box_w, box_h, bthick, border);

    /* Menu entries pinned to top of the box, inverted white bar on selection */
    int char_h = 8 * sy;
    int row_pad_y = (fb->w >= 900) ? 14 : 8;
    int row_h = char_h + row_pad_y * 2;
    int inner_x = margin_x + bthick + 8;
    int inner_w = box_w - (bthick + 8) * 2;
    int ry = box_y + bthick + 14;

    for (int i = 0; i < NUM_ITEMS; i++) {
        if (i == sel)
            fb_fill_rect(fb, inner_x, ry, inner_w, row_h, hi_bg);

        char line[96];
        snprintf(line, sizeof(line), "%c%s", (i == sel) ? '*' : ' ', menu_items[i].title);
        fb_draw_text_xy(fb, inner_x + 10, ry + row_pad_y, line, sx, sy, (i == sel) ? hi_fg : fg);
        ry += row_h;
    }

    /* Classic GNU GRUB footer help lines below the box */
    int fx = margin_x + 24;
    int fy = box_y + box_h + 44;
    int fline = 8 * fsy + 14;

    if (status_msg) {
        fb_draw_text_xy(fb, fx, fy, status_msg, sx, sy, 0xFFFFFF);
    } else {
        fb_draw_text_xy(fb, fx, fy, "Use the Vol+ and Vol- keys to select which entry is", fsx, fsy, fg);
        fy += fline;
        fb_draw_text_xy(fb, fx, fy, "highlighted.", fsx, fsy, fg);
        fy += fline;
        fb_draw_text_xy(fb, fx, fy, "Press Power to boot the selected OS.", fsx, fsy, fg);

        if (countdown_active) {
            char cbuf[96];
            fy += fline + 28;
            fb_draw_text_xy(fb, fx, fy, "The highlighted entry will be executed automatically", fsx, fsy, fg);
            fy += fline;
            snprintf(cbuf, sizeof(cbuf), "in %ds.", secs_left);
            fb_draw_text_xy(fb, fx, fy, cbuf, fsx, fsy, fg);
        }
    }

    fb_present(fb);
}

#define MAX_EV_FDS 16
static int ev_fds[MAX_EV_FDS];

static void scan_input_devices(void) {
    for (int i = 0; i < MAX_EV_FDS; i++) {
        if (ev_fds[i] >= 0) continue;
        char path[64];
        snprintf(path, sizeof(path), "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) ev_fds[i] = fd;
    }
}

static void close_input_devices(void) {
    for (int i = 0; i < MAX_EV_FDS; i++) {
        if (ev_fds[i] >= 0) {
            close(ev_fds[i]);
            ev_fds[i] = -1;
        }
    }
}

static int run_boot_menu(int default_sel, int timeout_sec) {
    for (int i = 0; i < MAX_EV_FDS; i++) ev_fds[i] = -1;

    FB fb;
    if (fb_init(&fb) < 0)
        return menu_items[default_sel].choice_id;

    int tty_fd = open("/dev/tty0", O_RDWR);
    if (tty_fd >= 0) ioctl(tty_fd, KDSETMODE, KD_GRAPHICS);

    scan_input_devices();

    int sel = default_sel;
    int countdown = 1;
    double deadline = now_sec() + (double)timeout_sec;
    int last_secs = timeout_sec;
    render_menu(&fb, sel, countdown, last_secs, NULL);

    int chosen = -1;
    while (chosen < 0) {
        scan_input_devices();

        struct pollfd pfds[MAX_EV_FDS];
        int np = 0;
        for (int i = 0; i < MAX_EV_FDS; i++) {
            if (ev_fds[i] >= 0) {
                pfds[np].fd = ev_fds[i];
                pfds[np].events = POLLIN;
                pfds[np].revents = 0;
                np++;
            }
        }

        if (np > 0) {
            int pr = poll(pfds, (nfds_t)np, 100);
            if (pr > 0) {
                for (int p = 0; p < np; p++) {
                    if (!(pfds[p].revents & POLLIN)) continue;
                    struct input_event ev;
                    while (read(pfds[p].fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
                        if (ev.type == EV_KEY && ev.value == 1) {
                            if (ev.code == KEY_VOLUMEUP || ev.code == KEY_UP) {
                                sel = (sel - 1 + NUM_ITEMS) % NUM_ITEMS;
                                countdown = 0;
                                render_menu(&fb, sel, 0, 0, NULL);
                            } else if (ev.code == KEY_VOLUMEDOWN || ev.code == KEY_DOWN) {
                                sel = (sel + 1) % NUM_ITEMS;
                                countdown = 0;
                                render_menu(&fb, sel, 0, 0, NULL);
                            } else if (ev.code == KEY_POWER || ev.code == KEY_ENTER) {
                                chosen = sel;
                                break;
                            }
                        }
                    }
                    if (chosen >= 0) break;
                }
            }
        } else {
            usleep(100000);
        }

        if (chosen < 0 && countdown) {
            double rem = deadline - now_sec();
            if (rem <= 0.0) {
                chosen = sel;
            } else {
                int s = (int)rem + 1;
                if (s > timeout_sec) s = timeout_sec;
                if (s != last_secs) {
                    last_secs = s;
                    render_menu(&fb, sel, 1, last_secs, NULL);
                }
            }
        }
    }

    char boot_msg[96];
    snprintf(boot_msg, sizeof(boot_msg), "Booting '%s'...", menu_items[chosen].title);
    render_menu(&fb, chosen, 0, 0, boot_msg);
    usleep(150000);

    int code = menu_items[chosen].choice_id;
    close_input_devices();

    if (code == 12) {
        /*
         * Normal boots carry androidboot.force_normal_boot="1" in /proc/bootconfig,
         * which makes vendor_boot's /system/bin/init boot Android instead of OrangeFox.
         * Reboot with reason "recovery" so MTK LK drops force_normal_boot and our
         * is_recovery_boot() chains straight into OrangeFox Recovery.
         */
        sync();
        syscall(SYS_reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2,
                LINUX_REBOOT_CMD_RESTART2, "recovery");
        for (;;) pause();
    } else if (code == 13) {
        sync();
        syscall(SYS_reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2,
                LINUX_REBOOT_CMD_RESTART2, "bootloader");
        for (;;) pause();
    } else if (code == 14) {
        sync();
        syscall(SYS_reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2,
                LINUX_REBOOT_CMD_POWER_OFF, NULL);
        for (;;) pause();
    }

    fb_fill_rect(&fb, 0, 0, (int)fb.w, (int)fb.h, 0x000000);
    fb_present(&fb);
    if (tty_fd >= 0) {
        ioctl(tty_fd, KDSETMODE, KD_TEXT);
        close(tty_fd);
    }
    fb_close(&fb);
    return code;
}

/* =========================================================================
 * Stage-1 /init Dispatcher
 * ========================================================================= */

static int is_recovery_boot(void) {
    int fd = open("/proc/bootconfig", O_RDONLY);
    if (fd < 0) return 0;
    char buf[16384];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return 0;
    buf[n] = '\0';
    return strstr(buf, "androidboot.force_normal_boot = \"1\"") == NULL;
}

static void boot_recovery(char **argv) {
    unlink("/init");
    unlink("/halium_rootfs.cpio.xz");
    unlink("/android_ramdisk.cpio.xz");
    symlink("/system/bin/init", "/init");
    execv("/system/bin/init", argv);
}

static void boot_android(char **argv) {
    unlink("/init");
    unlink("/halium_rootfs.cpio.xz");
    extract_cpio_xz("/android_ramdisk.cpio.xz", "/");
    unlink("/android_ramdisk.cpio.xz");
    execv("/init", argv);
}

static void boot_ubuntu_touch(int argc, char **argv) {
    static const char *drop_dirs[] = {
        "/FFiles", "/twres", "/res", "/sbin", "/bin",
        "/etc", "/system", "/vendor", "/odm"
    };
    static const char *drop_mods[] = {
        "/lib/modules/stub_scp.ko",
        "/lib/modules/clk-disable-unused.ko",
        "/lib/modules/ft3519t.ko"
    };

    unlink("/android_ramdisk.cpio.xz");
    unlink("/init");
    for (size_t i = 0; i < sizeof(drop_dirs) / sizeof(drop_dirs[0]); i++)
        rm_rf(drop_dirs[i]);
    for (size_t i = 0; i < sizeof(drop_mods) / sizeof(drop_mods[0]); i++)
        unlink(drop_mods[i]);

    mkdir("/bin", 0755);
    mkdir("/sbin", 0755);
    mkdir("/etc", 0755);

    extract_cpio_xz("/halium_rootfs.cpio.xz", "/");
    unlink("/halium_rootfs.cpio.xz");

    char **new_argv = (char **)calloc((size_t)argc + 3, sizeof(char *));
    if (!new_argv) _exit(1);
    new_argv[0] = "/bin/busybox";
    new_argv[1] = "sh";
    new_argv[2] = "/init";
    for (int i = 1; i < argc; i++) new_argv[i + 2] = argv[i];
    new_argv[argc + 2] = NULL;
    execv("/bin/busybox", new_argv);
}

int main(int argc, char **argv) {
    /* Host/CLI self-test mode for verifying XZ+ARM64+CPIO extraction */
    if (argc == 4 && strcmp(argv[1], "--extract-test") == 0) {
        mkdir_p(argv[3], 0755);
        int rc = extract_cpio_xz(argv[2], argv[3]);
        if (rc != 0) fprintf(stderr, "extract_cpio_xz failed: %d\n", rc);
        return rc == 0 ? 0 : 1;
    }

    /* Host preview renderer: dump 1080x2400 PPM screenshot of the GRUB UI */
    if (argc == 3 && strcmp(argv[1], "--preview-ppm") == 0) {
        FB fb;
        memset(&fb, 0, sizeof(fb));
        fb.w = 1080; fb.h = 2400; fb.bpp = 32; fb.stride = fb.w * 4;
        fb.r_off = 16; fb.r_len = 8; fb.g_off = 8; fb.g_len = 8; fb.b_off = 0; fb.b_len = 8;
        fb.frame_bytes = (size_t)fb.stride * fb.h;
        fb.fb_map = (uint8_t *)malloc(fb.frame_bytes);
        fb.backbuf = (uint8_t *)malloc(fb.frame_bytes);
        render_menu(&fb, 0, 1, 5, NULL);
        FILE *f = fopen(argv[2], "wb");
        if (f) {
            fprintf(f, "P6\n%u %u\n255\n", fb.w, fb.h);
            for (size_t i = 0; i < (size_t)fb.w * fb.h; i++) {
                uint32_t px = ((uint32_t *)fb.fb_map)[i];
                uint8_t rgb[3] = { (uint8_t)(px >> 16), (uint8_t)(px >> 8), (uint8_t)px };
                fwrite(rgb, 1, 3, f);
            }
            fclose(f);
        }
        return 0;
    }

    mkdir("/proc", 0755);
    mkdir("/sys", 0755);
    mkdir("/dev", 0755);
    mount("proc", "/proc", "proc", 0, NULL);
    mount("sysfs", "/sys", "sysfs", 0, NULL);

    /* Hardware Recovery key combo (Power + Vol Up): bypass menu directly */
    if (is_recovery_boot()) {
        umount("/proc");
        umount("/sys");
        boot_recovery(argv);
        return 1;
    }

    mount("devtmpfs", "/dev", "devtmpfs", 0, NULL);

    static const char *input_mods[] = {
        "/lib/modules/mrdump.ko",
        "/lib/modules/aee_aed.ko",
        "/lib/modules/aee_hangdet.ko",
        "/lib/modules/monitor_hang.ko",
        "/lib/modules/pinctrl-mtk-v2.ko",
        "/lib/modules/pinctrl-mt6789.ko",
        "/lib/modules/clk-common.ko",
        "/lib/modules/clk-mt6789.ko",
        "/lib/modules/clk-mt6789-bus.ko",
        "/lib/modules/mtk-pmic-wrap.ko",
        "/lib/modules/mt6397.ko",
        "/lib/modules/mtk-pmic-keys.ko",
        "/lib/modules/mtk-kpd.ko",
    };
    for (size_t i = 0; i < sizeof(input_mods) / sizeof(input_mods[0]); i++)
        load_module(input_mods[i]);

    /* Wait up to 1.0s for both mtk-kpd (Vol Down) and mtk-pmic-keys (Vol Up + Power) */
    for (int tries = 0; tries < 20; tries++) {
        if (access("/dev/input/event0", R_OK) == 0 && access("/dev/input/event1", R_OK) == 0)
            break;
        usleep(50000);
    }

    int choice = run_boot_menu(0, 5);

    if (umount("/dev") < 0) umount2("/dev", MNT_DETACH);
    if (umount("/sys") < 0) umount2("/sys", MNT_DETACH);
    if (umount("/proc") < 0) umount2("/proc", MNT_DETACH);

    if (choice == 11) {
        boot_android(argv);
    } else if (choice == 12) {
        boot_recovery(argv);
    } else {
        boot_ubuntu_touch(argc, argv);
    }

    /* Should never be reached */
    for (;;) pause();
    return 1;
}
