#define _GNU_SOURCE
#include <stddef.h>
#include <arm_neon.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <time.h>

typedef unsigned int EGLBoolean;
typedef unsigned int EGLenum;
typedef int32_t EGLint;
typedef intptr_t EGLAttrib;
typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef void *EGLSurface;
typedef void *EGLContext;
typedef void *EGLClientBuffer;
typedef void *EGLImage;
typedef void *EGLSync;
typedef void *EGLDeviceEXT;
typedef uint64_t EGLTime;
typedef void *EGLNativeDisplayType;
typedef uintptr_t EGLNativeWindowType;
typedef uintptr_t EGLNativePixmapType;
typedef void (*__eglMustCastToProperFunctionPointerType)(void);

#define EGL_TRUE 1
#define EGL_FALSE 0
#define EGL_NONE 0x3038
#define EGL_NO_DISPLAY ((EGLDisplay)0)
#define EGL_NO_SURFACE ((EGLSurface)0)
#define EGL_NO_CONTEXT ((EGLContext)0)
#define EGL_DRAW 0x3059
#define EGL_READ 0x305A
#define EGL_DEFAULT_DISPLAY ((EGLNativeDisplayType)0)
#define EGL_EXTENSIONS 0x3055
#define EGL_ALPHA_SIZE 0x3021
#define EGL_BLUE_SIZE 0x3022
#define EGL_GREEN_SIZE 0x3023
#define EGL_RED_SIZE 0x3024
#define EGL_DEPTH_SIZE 0x3025
#define EGL_STENCIL_SIZE 0x3026
#define EGL_CONFIG_ID 0x3028
#define EGL_NATIVE_VISUAL_ID 0x302E
#define EGL_SAMPLES 0x3031
#define EGL_SAMPLE_BUFFERS 0x3032
#define EGL_SURFACE_TYPE 0x3033
#define EGL_PBUFFER_BIT 0x0001
#define EGL_WINDOW_BIT 0x0004
#define EGL_WIDTH 0x3057
#define EGL_HEIGHT 0x3056
#define EGL_CONTEXT_CLIENT_VERSION 0x3098
#define EGL_OPENGL_ES_API 0x30A0
#define EGL_SYNC_FENCE_KHR 0x30F9

#define GL_RGBA 0x1908
#define GL_BGRA_EXT 0x80E1
#define GL_UNSIGNED_BYTE 0x1401
#define GL_EXTENSIONS 0x1F03
#define GL_PACK_ROW_LENGTH 0x0D02
#define GL_PACK_SKIP_ROWS 0x0D03
#define GL_PACK_SKIP_PIXELS 0x0D04
#define GL_PACK_ALIGNMENT 0x0D05
#define GL_PIXEL_PACK_BUFFER 0x88EB
#define GL_PIXEL_PACK_BUFFER_BINDING 0x88ED
#define GL_STREAM_READ 0x88E1
#define GL_MAP_READ_BIT 0x0001
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_READ_FRAMEBUFFER_BINDING 0x8CAA

#define NUM_SWIZ_THREADS 3
#define SWIZ_STRIP_ROWS 64
#define NUM_PBO_SLOTS 2
#define WINSURF_MAGIC 0x57494E53u

typedef unsigned long XID;
typedef XID Window;
typedef XID Drawable;
typedef XID VisualID;
typedef void Display;
typedef void *GC;
typedef struct {
    void *ext_data;
    VisualID visualid;
    int c_class;
    unsigned long red_mask, green_mask, blue_mask;
    int bits_per_rgb;
    int map_entries;
} Visual;

typedef struct {
    Visual *visual;
    VisualID visualid;
    int screen;
    int depth;
    int c_class;
    unsigned long red_mask, green_mask, blue_mask;
    int colormap_size;
    int bits_per_rgb;
} XVisualInfo;

typedef struct {
    int x, y;
    int width, height;
    int border_width;
    int depth;
    Visual *visual;
    Window root;
    int c_class;
    int bit_gravity;
    int win_gravity;
    int backing_store;
    unsigned long backing_planes;
    unsigned long backing_pixel;
    int save_under;
    XID colormap;
    int map_installed;
    int map_state;
    long all_event_masks;
    long your_event_mask;
    long do_not_propagate_mask;
    int override_redirect;
    void *screen;
} XWindowAttributes;

typedef struct {
    int width, height;
    int xoffset;
    int format;
    char *data;
    int byte_order;
    int bitmap_unit;
    int bitmap_bit_order;
    int bitmap_pad;
    int depth;
    int bytes_per_line;
    int bits_per_pixel;
    unsigned long red_mask;
    unsigned long green_mask;
    unsigned long blue_mask;
    void *obdata;
    struct {
        void *(*create_image)(void);
        int (*destroy_image)(void *);
        unsigned long (*get_pixel)(void *, int, int);
        int (*put_pixel)(void *, int, int, unsigned long);
        void *(*sub_image)(void *, int, int, unsigned int, unsigned int);
        int (*add_pixel)(void *, long);
    } f;
} XImage;

typedef struct {
    unsigned long shmseg;
    int shmid;
    char *shmaddr;
    int readOnly;
} XShmSegmentInfo;

static void *real_egl_handle = NULL;
static void *x11_handle = NULL;
static void *xext_handle = NULL;
static int debug_enabled = -1;
static int fake_device_obj = 0x4242;

static int (*pXInitThreads)(void) = NULL;
static Display *(*pXOpenDisplay)(const char *) = NULL;
static int (*pXCloseDisplay)(Display *) = NULL;
static int (*pXDefaultScreen)(Display *) = NULL;
static Visual *(*pXDefaultVisual)(Display *, int) = NULL;
static int (*pXDefaultDepth)(Display *, int) = NULL;
static XVisualInfo *(*pXGetVisualInfo)(Display *, long, XVisualInfo *, int *) = NULL;
static int (*pXFree)(void *) = NULL;
static int (*pXGetWindowAttributes)(Display *, Window, XWindowAttributes *) = NULL;
static GC (*pXCreateGC)(Display *, Drawable, unsigned long, void *) = NULL;
static int (*pXFreeGC)(Display *, GC) = NULL;
static int (*pXFlush)(Display *) = NULL;
static int (*pXSync)(Display *, int) = NULL;
static int (*pXPutImage)(Display *, Drawable, GC, XImage *, int, int, int, int, unsigned int, unsigned int) = NULL;
static XImage *(*pXCreateImage)(Display *, Visual *, unsigned int, int, int, char *, unsigned int, unsigned int, int, int) = NULL;
static int (*pXShmQueryExtension)(Display *) = NULL;
static XImage *(*pXShmCreateImage)(Display *, Visual *, unsigned int, int, char *, XShmSegmentInfo *, unsigned int, unsigned int) = NULL;
static int (*pXShmAttach)(Display *, XShmSegmentInfo *) = NULL;
static int (*pXShmDetach)(Display *, XShmSegmentInfo *) = NULL;
static int (*pXShmPutImage)(Display *, Drawable, GC, XImage *, int, int, int, int, unsigned int, unsigned int, int) = NULL;

static const unsigned char *(*pglGetString)(unsigned int) = NULL;
static void (*pglReadPixels)(int, int, int, int, unsigned int, unsigned int, void *) = NULL;
static void (*pglPixelStorei)(unsigned int, int) = NULL;
static void (*pglGetIntegerv)(unsigned int, int *) = NULL;
static void (*pglBindBuffer)(unsigned int, unsigned int) = NULL;
static void (*pglGenBuffers)(int, unsigned int *) = NULL;
static void (*pglDeleteBuffers)(int, const unsigned int *) = NULL;
static void (*pglBufferData)(unsigned int, ptrdiff_t, const void *, unsigned int) = NULL;
static void *(*pglMapBufferRange)(unsigned int, ptrdiff_t, ptrdiff_t, unsigned int) = NULL;
static unsigned char (*pglUnmapBuffer)(unsigned int) = NULL;
static void (*pglFlush)(void) = NULL;
static void (*pglBindFramebuffer)(unsigned int, unsigned int) = NULL;

static EGLSync (*peglCreateSyncKHR)(EGLDisplay, EGLenum, const EGLint *) = NULL;
static EGLBoolean (*peglDestroySyncKHR)(EGLDisplay, EGLSync) = NULL;
static EGLint (*peglClientWaitSyncKHR)(EGLDisplay, EGLSync, EGLint, EGLTime) = NULL;

static int gles_inited = 0;
static int bgra_supported = -1;

static Display *shared_xdisp = NULL;
static pthread_mutex_t surf_mu = PTHREAD_MUTEX_INITIALIZER;

#define MAX_SYNTH_CFGS 256
#define SYNTH_MAGIC 0x53594E43u
typedef struct {
    uint32_t magic;
    EGLint config_id;
    EGLConfig real_cfg;
    VisualID vid;
} SynthCfg;

static SynthCfg synth_cfgs[MAX_SYNTH_CFGS];
static int num_synth_cfgs = 0;

static inline double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static EGLConfig unwrap_cfg(EGLConfig c) {
    if (!c) return c;
    uintptr_t p = (uintptr_t)c;
    if (p >= (uintptr_t)&synth_cfgs[0] && p < (uintptr_t)&synth_cfgs[MAX_SYNTH_CFGS]) {
        SynthCfg *sc = (SynthCfg *)c;
        if (sc->magic == SYNTH_MAGIC) return sc->real_cfg;
    }
    return c;
}

static SynthCfg *as_synth(EGLConfig c) {
    if (!c) return NULL;
    uintptr_t p = (uintptr_t)c;
    if (p >= (uintptr_t)&synth_cfgs[0] && p < (uintptr_t)&synth_cfgs[MAX_SYNTH_CFGS]) {
        SynthCfg *sc = (SynthCfg *)c;
        if (sc->magic == SYNTH_MAGIC) return sc;
    }
    return NULL;
}

typedef struct {
    XImage *img;
    XShmSegmentInfo shminfo;
    int use_shm;
} XBuf;

typedef struct WinSurf {
    uint32_t magic;
    EGLSurface pbuf;
    EGLDisplay dpy;
    EGLConfig cfg;
    Window xwin;
    VisualID xvis_id;
    int xdepth;
    GC sync_gc;
    int pbuf_w;
    int pbuf_h;

    /* Sync fallback buffer */
    XBuf sync_xbuf;
    uint8_t *readbuf;
    size_t readbuf_sz;

    /* Async shared-context BGRA PBO present thread */
    int async_disabled;
    int async_active;
    EGLContext owner_ctx;
    unsigned int pbo[NUM_PBO_SLOTS];
    size_t pbo_sz;
    int use_bgra;

    pthread_t p_thread;
    pthread_mutex_t p_mu;
    pthread_cond_t p_cv;
    int p_init_state; /* 0 = pending, 1 = ok, -1 = failed */
    int p_stop;
    int prod_slot;
    int slot_ready[NUM_PBO_SLOTS];
    EGLSync slot_sync[NUM_PBO_SLOTS];
    int slot_W[NUM_PBO_SLOTS];
    int slot_H[NUM_PBO_SLOTS];
    int slot_fb[NUM_PBO_SLOTS];
    double slot_t0[NUM_PBO_SLOTS];
    double slot_t_sub[NUM_PBO_SLOTS];

    int frame_cnt;
    struct WinSurf *next;
} WinSurf;

static WinSurf *win_surfs = NULL;

typedef struct {
    const uint8_t *src;
    uint8_t *dst_base;
    int pw, ph, dst_stride;
    int already_bgra;
} SwizJob;

static pthread_t swiz_threads[NUM_SWIZ_THREADS];
static pthread_mutex_t swiz_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t swiz_start_cv = PTHREAD_COND_INITIALIZER;
static pthread_cond_t swiz_done_cv = PTHREAD_COND_INITIALIZER;
static int swiz_pool_inited = 0;
static uint64_t swiz_gen = 0;
static int swiz_remaining = 0;
static int swiz_next_row = 0;
static SwizJob swiz_job;

static inline void swizzle_rgba_to_bgra_row(const uint8_t *src, uint8_t *dst, int w) {
    const uint8x16_t mask = { 2, 1, 0, 3, 6, 5, 4, 7, 10, 9, 8, 11, 14, 13, 12, 15 };
    int x = 0;
    for (; x + 16 <= w; x += 16) {
        const uint8_t *s = src + x * 4;
        uint8_t *d = dst + x * 4;
        uint8x16_t v0 = vld1q_u8(s);
        uint8x16_t v1 = vld1q_u8(s + 16);
        uint8x16_t v2 = vld1q_u8(s + 32);
        uint8x16_t v3 = vld1q_u8(s + 48);
        vst1q_u8(d, vqtbl1q_u8(v0, mask));
        vst1q_u8(d + 16, vqtbl1q_u8(v1, mask));
        vst1q_u8(d + 32, vqtbl1q_u8(v2, mask));
        vst1q_u8(d + 48, vqtbl1q_u8(v3, mask));
    }
    for (; x + 4 <= w; x += 4) {
        uint8x16_t v = vld1q_u8(src + x * 4);
        vst1q_u8(dst + x * 4, vqtbl1q_u8(v, mask));
    }
    for (; x < w; x++) {
        dst[x * 4 + 0] = src[x * 4 + 2];
        dst[x * 4 + 1] = src[x * 4 + 1];
        dst[x * 4 + 2] = src[x * 4 + 0];
        dst[x * 4 + 3] = src[x * 4 + 3];
    }
}

static void swiz_slice(const SwizJob *j, int y0, int y1) {
    size_t row_bytes = (size_t)j->pw * 4;
    if (j->already_bgra) {
        for (int sy = y0; sy < y1; sy++) {
            const uint8_t *srow = j->src + (size_t)sy * row_bytes;
            int dy = j->ph - 1 - sy;
            uint8_t *drow = j->dst_base + (size_t)dy * (size_t)j->dst_stride;
            memcpy(drow, srow, row_bytes);
        }
    } else {
        for (int sy = y0; sy < y1; sy++) {
            const uint8_t *srow = j->src + (size_t)sy * row_bytes;
            int dy = j->ph - 1 - sy;
            uint8_t *drow = j->dst_base + (size_t)dy * (size_t)j->dst_stride;
            swizzle_rgba_to_bgra_row(srow, drow, j->pw);
        }
    }
}

/* Lock-free work-stealing loop so big Cortex-A76 cores never stall waiting
 * on slower Cortex-A55 cores. */
static void swiz_work_steal(const SwizJob *j) {
    for (;;) {
        int y0 = __atomic_fetch_add(&swiz_next_row, SWIZ_STRIP_ROWS, __ATOMIC_RELAXED);
        if (y0 >= j->ph) break;
        int y1 = y0 + SWIZ_STRIP_ROWS;
        if (y1 > j->ph) y1 = j->ph;
        swiz_slice(j, y0, y1);
    }
}

static void *swiz_worker(void *arg) {
    (void)arg;
    uint64_t my_gen = 0;
    for (;;) {
        pthread_mutex_lock(&swiz_mu);
        while (swiz_gen == my_gen) pthread_cond_wait(&swiz_start_cv, &swiz_mu);
        my_gen = swiz_gen;
        SwizJob job = swiz_job;
        pthread_mutex_unlock(&swiz_mu);

        swiz_work_steal(&job);

        pthread_mutex_lock(&swiz_mu);
        if (--swiz_remaining == 0) pthread_cond_signal(&swiz_done_cv);
        pthread_mutex_unlock(&swiz_mu);
    }
    return NULL;
}

static void run_parallel_flip(const SwizJob *job) {
    if (job->ph < 256) {
        swiz_slice(job, 0, job->ph);
        return;
    }
    pthread_mutex_lock(&swiz_mu);
    if (!swiz_pool_inited) {
        for (int i = 0; i < NUM_SWIZ_THREADS; i++) {
            pthread_create(&swiz_threads[i], NULL, swiz_worker, (void *)(intptr_t)i);
        }
        swiz_pool_inited = 1;
    }
    swiz_job = *job;
    __atomic_store_n(&swiz_next_row, 0, __ATOMIC_RELEASE);
    swiz_remaining = NUM_SWIZ_THREADS;
    swiz_gen++;
    pthread_cond_broadcast(&swiz_start_cv);
    pthread_mutex_unlock(&swiz_mu);

    swiz_work_steal(job);

    pthread_mutex_lock(&swiz_mu);
    while (swiz_remaining > 0) pthread_cond_wait(&swiz_done_cv, &swiz_mu);
    pthread_mutex_unlock(&swiz_mu);
}

static int is_debug(void) {
    if (debug_enabled < 0) {
        const char *e = getenv("HYBRIS_EGL_DEBUG");
        debug_enabled = (e && e[0] == '1') ? 1 : 0;
    }
    return debug_enabled;
}

static void *get_real_handle(void) {
    if (!real_egl_handle) {
        real_egl_handle = dlopen("/usr/lib/aarch64-linux-gnu/libEGL.so.1.1.0", RTLD_LAZY | RTLD_LOCAL);
        if (!real_egl_handle) real_egl_handle = dlopen("/usr/lib/aarch64-linux-gnu/libEGL_libhybris.so.0", RTLD_LAZY | RTLD_LOCAL);
    }
    return real_egl_handle;
}

static void *resolve(const char *name) {
    void *h = get_real_handle();
    return h ? dlsym(h, name) : NULL;
}

static void init_gles(void) {
    if (gles_inited) return;
    typedef __eglMustCastToProperFunctionPointerType (*gpa_t)(const char *);
    gpa_t gpa = (gpa_t)resolve("eglGetProcAddress");
    if (gpa) {
        pglGetString = (void *)gpa("glGetString");
        pglReadPixels = (void *)gpa("glReadPixels");
        pglPixelStorei = (void *)gpa("glPixelStorei");
        pglGetIntegerv = (void *)gpa("glGetIntegerv");
        pglBindBuffer = (void *)gpa("glBindBuffer");
        pglGenBuffers = (void *)gpa("glGenBuffers");
        pglDeleteBuffers = (void *)gpa("glDeleteBuffers");
        pglBufferData = (void *)gpa("glBufferData");
        pglMapBufferRange = (void *)gpa("glMapBufferRange");
        pglUnmapBuffer = (void *)gpa("glUnmapBuffer");
        pglFlush = (void *)gpa("glFlush");
        pglBindFramebuffer = (void *)gpa("glBindFramebuffer");
        peglCreateSyncKHR = (void *)gpa("eglCreateSyncKHR");
        peglDestroySyncKHR = (void *)gpa("eglDestroySyncKHR");
        peglClientWaitSyncKHR = (void *)gpa("eglClientWaitSyncKHR");
        gles_inited = 1;
    }
}

static int check_bgra_support(void) {
    if (bgra_supported >= 0) return bgra_supported;
    if (pglGetString) {
        const char *exts = (const char *)pglGetString(GL_EXTENSIONS);
        if (exts && strstr(exts, "GL_EXT_read_format_bgra")) {
            bgra_supported = 1;
            return 1;
        }
    }
    bgra_supported = 0;
    return 0;
}

static void init_x11(void) {
    if (shared_xdisp) return;
    const char *disp_env = getenv("DISPLAY");
    if (!disp_env || !disp_env[0]) return;
    x11_handle = dlopen("libX11.so.6", RTLD_LAZY | RTLD_LOCAL);
    if (!x11_handle) return;
    pXInitThreads = dlsym(x11_handle, "XInitThreads");
    if (pXInitThreads) pXInitThreads();
    pXOpenDisplay = dlsym(x11_handle, "XOpenDisplay");
    pXCloseDisplay = dlsym(x11_handle, "XCloseDisplay");
    pXDefaultScreen = dlsym(x11_handle, "XDefaultScreen");
    pXDefaultVisual = dlsym(x11_handle, "XDefaultVisual");
    pXDefaultDepth = dlsym(x11_handle, "XDefaultDepth");
    pXGetVisualInfo = dlsym(x11_handle, "XGetVisualInfo");
    pXFree = dlsym(x11_handle, "XFree");
    pXGetWindowAttributes = dlsym(x11_handle, "XGetWindowAttributes");
    pXCreateGC = dlsym(x11_handle, "XCreateGC");
    pXFreeGC = dlsym(x11_handle, "XFreeGC");
    pXFlush = dlsym(x11_handle, "XFlush");
    pXSync = dlsym(x11_handle, "XSync");
    pXPutImage = dlsym(x11_handle, "XPutImage");
    pXCreateImage = dlsym(x11_handle, "XCreateImage");
    xext_handle = dlopen("libXext.so.6", RTLD_LAZY | RTLD_LOCAL);
    if (xext_handle) {
        pXShmQueryExtension = dlsym(xext_handle, "XShmQueryExtension");
        pXShmCreateImage = dlsym(xext_handle, "XShmCreateImage");
        pXShmAttach = dlsym(xext_handle, "XShmAttach");
        pXShmDetach = dlsym(xext_handle, "XShmDetach");
        pXShmPutImage = dlsym(xext_handle, "XShmPutImage");
    }
    if (pXOpenDisplay) shared_xdisp = pXOpenDisplay(NULL);
}

static Visual *lookup_visual(Display *xdisp, VisualID vid, int *depth_out) {
    if (!xdisp) return NULL;
    int scr = pXDefaultScreen(xdisp);
    if (vid && pXGetVisualInfo) {
        XVisualInfo tmpl;
        memset(&tmpl, 0, sizeof(tmpl));
        tmpl.visualid = vid;
        int n = 0;
        XVisualInfo *vi = pXGetVisualInfo(xdisp, 1L, &tmpl, &n);
        if (vi && n > 0) {
            Visual *v = vi[0].visual;
            if (depth_out) *depth_out = vi[0].depth;
            if (pXFree) pXFree(vi);
            return v;
        }
        if (vi && pXFree) pXFree(vi);
    }
    if (depth_out) *depth_out = pXDefaultDepth(xdisp, scr);
    return pXDefaultVisual(xdisp, scr);
}

static void destroy_xbuf(Display *xdisp, XBuf *xb) {
    if (!xb || !xb->img) return;
    if (xb->use_shm && xdisp && pXShmDetach) {
        pXShmDetach(xdisp, &xb->shminfo);
        if (xb->shminfo.shmaddr && xb->shminfo.shmaddr != (char *)-1) shmdt(xb->shminfo.shmaddr);
        if (xb->shminfo.shmid >= 0) shmctl(xb->shminfo.shmid, IPC_RMID, NULL);
        xb->img->data = NULL;
    }
    if (xb->img->f.destroy_image) xb->img->f.destroy_image(xb->img);
    xb->img = NULL;
    xb->use_shm = 0;
}

static int alloc_xbuf(Display *xdisp, VisualID vid, int pref_depth, int w, int h, XBuf *xb) {
    destroy_xbuf(xdisp, xb);
    if (!xdisp || w <= 0 || h <= 0) return 0;
    int depth = pref_depth;
    Visual *vis = lookup_visual(xdisp, vid, &depth);
    if (!vis) return 0;
    if (pXShmQueryExtension && pXShmQueryExtension(xdisp) && pXShmCreateImage && pXShmAttach) {
        memset(&xb->shminfo, 0, sizeof(xb->shminfo));
        xb->shminfo.shmid = -1;
        XImage *img = pXShmCreateImage(xdisp, vis, (unsigned int)depth, 2, NULL, &xb->shminfo, (unsigned int)w, (unsigned int)h);
        if (img) {
            size_t sz = (size_t)img->bytes_per_line * (size_t)img->height;
            xb->shminfo.shmid = shmget(IPC_PRIVATE, sz, IPC_CREAT | 0600);
            if (xb->shminfo.shmid >= 0) {
                xb->shminfo.shmaddr = (char *)shmat(xb->shminfo.shmid, NULL, 0);
                if (xb->shminfo.shmaddr != (char *)-1) {
                    img->data = xb->shminfo.shmaddr;
                    xb->shminfo.readOnly = 0;
                    if (pXShmAttach(xdisp, &xb->shminfo)) {
                        pXSync(xdisp, 0);
                        shmctl(xb->shminfo.shmid, IPC_RMID, NULL);
                        xb->shminfo.shmid = -1;
                        xb->img = img;
                        xb->use_shm = 1;
                    }
                }
            }
            if (!xb->use_shm) {
                if (xb->shminfo.shmaddr && xb->shminfo.shmaddr != (char *)-1) shmdt(xb->shminfo.shmaddr);
                if (xb->shminfo.shmid >= 0) shmctl(xb->shminfo.shmid, IPC_RMID, NULL);
                img->data = NULL;
                if (img->f.destroy_image) img->f.destroy_image(img);
            }
        }
    }
    if (!xb->img && pXCreateImage) {
        char *buf = (char *)malloc((size_t)w * (size_t)h * 4);
        xb->img = pXCreateImage(xdisp, vis, (unsigned int)depth, 2, 0, buf, (unsigned int)w, (unsigned int)h, 32, 0);
        xb->use_shm = 0;
    }
    return xb->img != NULL;
}

static void build_synth_configs(EGLDisplay dpy) {
    if (num_synth_cfgs > 0 || !shared_xdisp || !pXGetVisualInfo) return;
    typedef EGLBoolean (*gc_t)(EGLDisplay, EGLConfig *, EGLint, EGLint *);
    typedef EGLBoolean (*ga_t)(EGLDisplay, EGLConfig, EGLint, EGLint *);
    gc_t real_gc = (gc_t)resolve("eglGetConfigs");
    ga_t real_ga = (ga_t)resolve("eglGetConfigAttrib");
    if (!real_gc || !real_ga) return;

    EGLConfig raw[64];
    EGLint nraw = 0;
    if (!real_gc(dpy, raw, 64, &nraw) || nraw <= 0) return;

    EGLConfig best_rgba = NULL, best_rgb = NULL;
    int best_rgba_ds = 0, best_rgb_ds = 0;
    for (int i = 0; i < nraw; i++) {
        EGLint r = 0, g = 0, b = 0, a = 0, d = 0, s = 0, sb = 0, sm = 0;
        real_ga(dpy, raw[i], EGL_RED_SIZE, &r);
        real_ga(dpy, raw[i], EGL_GREEN_SIZE, &g);
        real_ga(dpy, raw[i], EGL_BLUE_SIZE, &b);
        real_ga(dpy, raw[i], EGL_ALPHA_SIZE, &a);
        real_ga(dpy, raw[i], EGL_DEPTH_SIZE, &d);
        real_ga(dpy, raw[i], EGL_STENCIL_SIZE, &s);
        real_ga(dpy, raw[i], EGL_SAMPLE_BUFFERS, &sb);
        real_ga(dpy, raw[i], EGL_SAMPLES, &sm);
        if (r == 8 && g == 8 && b == 8 && sb == 0 && sm == 0) {
            if (a == 8 && (!best_rgba || (!best_rgba_ds && d == 24 && s == 8))) {
                best_rgba = raw[i];
                if (d == 24 && s == 8) best_rgba_ds = 1;
            }
            if (a == 0 && (!best_rgb || (!best_rgb_ds && d == 24 && s == 8))) {
                best_rgb = raw[i];
                if (d == 24 && s == 8) best_rgb_ds = 1;
            }
        }
    }
    if (!best_rgba) best_rgba = raw[0];
    if (!best_rgb) best_rgb = best_rgba;

    int nvis = 0;
    XVisualInfo *vis = pXGetVisualInfo(shared_xdisp, 0, NULL, &nvis);
    if (!vis) return;
    for (int pass = 0; pass < 2; pass++) {
        int want_depth = (pass == 0) ? 32 : 24;
        EGLConfig base_cfg = (pass == 0) ? best_rgba : best_rgb;
        for (int i = 0; i < nvis && num_synth_cfgs < MAX_SYNTH_CFGS; i++) {
            if (vis[i].c_class == 4 && vis[i].depth == want_depth) {
                SynthCfg *sc = &synth_cfgs[num_synth_cfgs];
                sc->magic = SYNTH_MAGIC;
                sc->config_id = num_synth_cfgs + 1;
                sc->real_cfg = base_cfg;
                sc->vid = vis[i].visualid;
                num_synth_cfgs++;
            }
        }
    }
    if (pXFree) pXFree(vis);
}

static WinSurf *find_winsurf_locked(EGLSurface s) {
    for (WinSurf *w = win_surfs; w; w = w->next) {
        if ((EGLSurface)w == s || w->pbuf == s) return w;
    }
    return NULL;
}

static EGLSurface unwrap_surf_locked(EGLSurface s) {
    if (!s) return s;
    for (WinSurf *w = win_surfs; w; w = w->next) {
        if ((EGLSurface)w == s) return w->pbuf;
    }
    return s;
}

static EGLSurface wrap_surf_locked(EGLSurface real_s) {
    if (!real_s) return real_s;
    for (WinSurf *w = win_surfs; w; w = w->next) {
        if (w->pbuf == real_s) return (EGLSurface)w;
    }
    return real_s;
}

static void *present_thread_fn(void *arg) {
    WinSurf *ws = (WinSurf *)arg;

    typedef EGLBoolean (*ba_t)(EGLenum);
    typedef EGLContext (*cc_t)(EGLDisplay, EGLConfig, EGLContext, const EGLint *);
    typedef EGLSurface (*cp_t)(EGLDisplay, EGLConfig, const EGLint *);
    typedef EGLBoolean (*mc_t)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
    typedef EGLBoolean (*ds_t)(EGLDisplay, EGLSurface);
    typedef EGLBoolean (*dc_t)(EGLDisplay, EGLContext);
    typedef EGLBoolean (*rt_t)(void);

    ba_t real_ba = (ba_t)resolve("eglBindAPI");
    cc_t real_cc = (cc_t)resolve("eglCreateContext");
    cp_t real_cp = (cp_t)resolve("eglCreatePbufferSurface");
    mc_t real_mc = (mc_t)resolve("eglMakeCurrent");
    ds_t real_ds = (ds_t)resolve("eglDestroySurface");
    dc_t real_dc = (dc_t)resolve("eglDestroyContext");
    rt_t real_rt = (rt_t)resolve("eglReleaseThread");

    if (real_ba) real_ba(EGL_OPENGL_ES_API);
    EGLint cattrs[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    EGLContext shared_ctx = real_cc ? real_cc(ws->dpy, ws->cfg, ws->owner_ctx, cattrs) : EGL_NO_CONTEXT;
    EGLint pattrs[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
    EGLSurface tiny_pbuf = (shared_ctx && real_cp) ? real_cp(ws->dpy, ws->cfg, pattrs) : EGL_NO_SURFACE;
    EGLBoolean mc_ok = (shared_ctx && tiny_pbuf && real_mc) ? real_mc(ws->dpy, tiny_pbuf, tiny_pbuf, shared_ctx) : EGL_FALSE;

    Display *p_xdisp = (mc_ok && pXOpenDisplay) ? pXOpenDisplay(NULL) : NULL;
    GC p_gc = (p_xdisp && pXCreateGC) ? pXCreateGC(p_xdisp, (Drawable)ws->xwin, 0, NULL) : NULL;
    XBuf p_xbuf[NUM_PBO_SLOTS];
    memset(p_xbuf, 0, sizeof(p_xbuf));

    int ok = (mc_ok && p_xdisp && p_gc) ? 1 : 0;
    if (ok) {
        for (int i = 0; i < NUM_PBO_SLOTS; i++) {
            if (!alloc_xbuf(p_xdisp, ws->xvis_id, ws->xdepth, ws->pbuf_w, ws->pbuf_h, &p_xbuf[i])) {
                ok = 0;
                break;
            }
        }
    }

    pthread_mutex_lock(&ws->p_mu);
    ws->p_init_state = ok ? 1 : -1;
    pthread_cond_broadcast(&ws->p_cv);
    pthread_mutex_unlock(&ws->p_mu);

    if (!ok) {
        for (int i = 0; i < NUM_PBO_SLOTS; i++) destroy_xbuf(p_xdisp, &p_xbuf[i]);
        if (p_gc && p_xdisp && pXFreeGC) pXFreeGC(p_xdisp, p_gc);
        if (p_xdisp && pXCloseDisplay) pXCloseDisplay(p_xdisp);
        if (mc_ok && real_mc) real_mc(ws->dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (tiny_pbuf && real_ds) real_ds(ws->dpy, tiny_pbuf);
        if (shared_ctx && real_dc) real_dc(ws->dpy, shared_ctx);
        if (real_rt) real_rt();
        return NULL;
    }

    int cons_slot = 0;
    int presented = 0;
    for (;;) {
        pthread_mutex_lock(&ws->p_mu);
        while (!ws->slot_ready[cons_slot] && !ws->p_stop) {
            pthread_cond_wait(&ws->p_cv, &ws->p_mu);
        }
        if (!ws->slot_ready[cons_slot] && ws->p_stop) {
            pthread_mutex_unlock(&ws->p_mu);
            break;
        }
        EGLSync sy = ws->slot_sync[cons_slot];
        int W = ws->slot_W[cons_slot];
        int H = ws->slot_H[cons_slot];
        int fb = ws->slot_fb[cons_slot];
        double t0 = ws->slot_t0[cons_slot];
        double t_sub = ws->slot_t_sub[cons_slot];
        pthread_mutex_unlock(&ws->p_mu);

        if (sy && peglClientWaitSyncKHR) {
            peglClientWaitSyncKHR(ws->dpy, sy, 0, 1000000000ULL);
            if (peglDestroySyncKHR) peglDestroySyncKHR(ws->dpy, sy);
        }

        double t_wait = is_debug() ? now_ms() : 0.0;

        XBuf *xb = &p_xbuf[cons_slot];
        if (!xb->img || xb->img->width != W || xb->img->height != H) {
            alloc_xbuf(p_xdisp, ws->xvis_id, ws->xdepth, W, H, xb);
        }

        if (xb->img && W > 0 && H > 0) {
            size_t sz = (size_t)W * (size_t)H * 4;
            pglBindBuffer(GL_PIXEL_PACK_BUFFER, ws->pbo[cons_slot]);
            const uint8_t *mapped = (const uint8_t *)pglMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, (ptrdiff_t)sz, GL_MAP_READ_BIT);
            double t_map = is_debug() ? now_ms() : 0.0;
            if (mapped) {
                SwizJob job;
                job.src = mapped;
                job.dst_base = (uint8_t *)xb->img->data;
                job.pw = W;
                job.ph = H;
                job.dst_stride = xb->img->bytes_per_line;
                job.already_bgra = ws->use_bgra;
                run_parallel_flip(&job);
                pglUnmapBuffer(GL_PIXEL_PACK_BUFFER);
            }
            pglBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

            double t_flip = is_debug() ? now_ms() : 0.0;
            if (xb->use_shm && pXShmPutImage) {
                pXShmPutImage(p_xdisp, (Drawable)ws->xwin, p_gc, xb->img,
                              0, 0, 0, 0, (unsigned int)W, (unsigned int)H, 0);
            } else if (pXPutImage) {
                pXPutImage(p_xdisp, (Drawable)ws->xwin, p_gc, xb->img,
                           0, 0, 0, 0, (unsigned int)W, (unsigned int)H);
            }
            if (pXFlush) pXFlush(p_xdisp);

            presented++;
            if (is_debug() && (presented <= 5 || presented % 30 == 0)) {
                double t_end = now_ms();
                fprintf(stderr, "[HYBRIS_EGL] async#%d xwin=0x%lx fb=%d %dx%d bgra=%d sub=%.1fms wait=%.1fms map=%.1fms copy=%.1fms e2e=%.1fms\n",
                        presented, (unsigned long)ws->xwin, fb, W, H, ws->use_bgra,
                        t_sub - t0, t_wait - t_sub, t_map - t_wait, t_flip - t_map, t_end - t0);
            }
        }

        pthread_mutex_lock(&ws->p_mu);
        ws->slot_ready[cons_slot] = 0;
        ws->slot_sync[cons_slot] = NULL;
        pthread_cond_broadcast(&ws->p_cv);
        pthread_mutex_unlock(&ws->p_mu);

        cons_slot = (cons_slot + 1) % NUM_PBO_SLOTS;
    }

    if (pglDeleteBuffers) pglDeleteBuffers(NUM_PBO_SLOTS, ws->pbo);
    for (int i = 0; i < NUM_PBO_SLOTS; i++) {
        ws->pbo[i] = 0;
        destroy_xbuf(p_xdisp, &p_xbuf[i]);
    }
    if (p_gc && p_xdisp && pXFreeGC) pXFreeGC(p_xdisp, p_gc);
    if (p_xdisp && pXCloseDisplay) pXCloseDisplay(p_xdisp);
    if (real_mc) real_mc(ws->dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (tiny_pbuf && real_ds) real_ds(ws->dpy, tiny_pbuf);
    if (shared_ctx && real_dc) real_dc(ws->dpy, shared_ctx);
    if (real_rt) real_rt();
    return NULL;
}

static void teardown_async_presenter(WinSurf *ws) {
    if (!ws || !ws->async_active) return;
    pthread_mutex_lock(&ws->p_mu);
    ws->p_stop = 1;
    pthread_cond_broadcast(&ws->p_cv);
    pthread_mutex_unlock(&ws->p_mu);
    pthread_join(ws->p_thread, NULL);
    ws->async_active = 0;
    ws->owner_ctx = EGL_NO_CONTEXT;
    ws->pbo_sz = 0;
    ws->p_stop = 0;
    ws->p_init_state = 0;
    ws->prod_slot = 0;
    for (int i = 0; i < NUM_PBO_SLOTS; i++) {
        ws->slot_ready[i] = 0;
        ws->slot_sync[i] = NULL;
        ws->pbo[i] = 0;
    }
}

static int init_async_presenter(WinSurf *ws, EGLContext cur_ctx, int W, int H) {
    if (ws->async_disabled || cur_ctx == EGL_NO_CONTEXT) return 0;
    if (!pglGenBuffers || !pglBindBuffer || !pglBufferData || !pglMapBufferRange ||
        !pglUnmapBuffer || !pglFlush || !peglCreateSyncKHR || !peglClientWaitSyncKHR || !peglDestroySyncKHR) {
        ws->async_disabled = 1;
        return 0;
    }

    size_t sz = (size_t)W * (size_t)H * 4;
    int prev_pbo = 0;
    if (pglGetIntegerv) pglGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &prev_pbo);

    pglGenBuffers(NUM_PBO_SLOTS, ws->pbo);
    for (int i = 0; i < NUM_PBO_SLOTS; i++) {
        pglBindBuffer(GL_PIXEL_PACK_BUFFER, ws->pbo[i]);
        pglBufferData(GL_PIXEL_PACK_BUFFER, (ptrdiff_t)sz, NULL, GL_STREAM_READ);
    }
    pglBindBuffer(GL_PIXEL_PACK_BUFFER, (unsigned int)prev_pbo);
    pglFlush();

    ws->owner_ctx = cur_ctx;
    ws->pbo_sz = sz;
    ws->use_bgra = check_bgra_support();
    ws->p_init_state = 0;
    ws->p_stop = 0;
    ws->prod_slot = 0;
    for (int i = 0; i < NUM_PBO_SLOTS; i++) {
        ws->slot_ready[i] = 0;
        ws->slot_sync[i] = NULL;
    }

    if (pthread_create(&ws->p_thread, NULL, present_thread_fn, ws) != 0) {
        if (pglDeleteBuffers) pglDeleteBuffers(NUM_PBO_SLOTS, ws->pbo);
        memset(ws->pbo, 0, sizeof(ws->pbo));
        ws->async_disabled = 1;
        return 0;
    }

    pthread_mutex_lock(&ws->p_mu);
    while (ws->p_init_state == 0) pthread_cond_wait(&ws->p_cv, &ws->p_mu);
    int st = ws->p_init_state;
    pthread_mutex_unlock(&ws->p_mu);

    if (st != 1) {
        pthread_join(ws->p_thread, NULL);
        if (pglDeleteBuffers) pglDeleteBuffers(NUM_PBO_SLOTS, ws->pbo);
        memset(ws->pbo, 0, sizeof(ws->pbo));
        ws->owner_ctx = EGL_NO_CONTEXT;
        ws->pbo_sz = 0;
        ws->async_disabled = 1;
        return 0;
    }

    ws->async_active = 1;
    return 1;
}

static void maybe_resize_pbuf_locked(WinSurf *ws) {
    if (!ws || !shared_xdisp || !pXGetWindowAttributes) return;
    XWindowAttributes attr;
    memset(&attr, 0, sizeof(attr));
    if (!pXGetWindowAttributes(shared_xdisp, ws->xwin, &attr)) return;
    if (attr.width <= 0 || attr.height <= 0) return;
    if (attr.width == ws->pbuf_w && attr.height == ws->pbuf_h) return;

    typedef EGLSurface (*cp_t)(EGLDisplay, EGLConfig, const EGLint *);
    typedef EGLBoolean (*ds_t)(EGLDisplay, EGLSurface);
    typedef EGLSurface (*gcs_t)(EGLint);
    typedef EGLContext (*gcc_t)(void);
    typedef EGLBoolean (*mc_t)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
    static cp_t real_cp = NULL;
    static ds_t real_ds = NULL;
    static gcs_t real_gcs = NULL;
    static gcc_t real_gcc = NULL;
    static mc_t real_mc = NULL;
    if (!real_cp) real_cp = (cp_t)resolve("eglCreatePbufferSurface");
    if (!real_ds) real_ds = (ds_t)resolve("eglDestroySurface");
    if (!real_gcs) real_gcs = (gcs_t)resolve("eglGetCurrentSurface");
    if (!real_gcc) real_gcc = (gcc_t)resolve("eglGetCurrentContext");
    if (!real_mc) real_mc = (mc_t)resolve("eglMakeCurrent");
    if (!real_cp || !real_ds) return;

    if (ws->async_active) {
        pthread_mutex_lock(&ws->p_mu);
        for (int i = 0; i < NUM_PBO_SLOTS; i++) {
            while (ws->slot_ready[i]) pthread_cond_wait(&ws->p_cv, &ws->p_mu);
        }
        pthread_mutex_unlock(&ws->p_mu);
    }

    EGLint pattrs[] = { EGL_WIDTH, (EGLint)attr.width, EGL_HEIGHT, (EGLint)attr.height, EGL_NONE };
    EGLSurface new_pbuf = real_cp(ws->dpy, ws->cfg, pattrs);
    if (new_pbuf == EGL_NO_SURFACE) return;

    EGLSurface old_pbuf = ws->pbuf;
    EGLSurface cur_draw = real_gcs ? real_gcs(EGL_DRAW) : EGL_NO_SURFACE;
    EGLSurface cur_read = real_gcs ? real_gcs(EGL_READ) : EGL_NO_SURFACE;
    EGLContext cur_ctx = real_gcc ? real_gcc() : EGL_NO_CONTEXT;
    if (cur_ctx != EGL_NO_CONTEXT && (cur_draw == old_pbuf || cur_read == old_pbuf) && real_mc) {
        real_mc(ws->dpy,
                cur_draw == old_pbuf ? new_pbuf : cur_draw,
                cur_read == old_pbuf ? new_pbuf : cur_read,
                cur_ctx);
    }
    real_ds(ws->dpy, old_pbuf);
    ws->pbuf = new_pbuf;
    ws->pbuf_w = attr.width;
    ws->pbuf_h = attr.height;
    if (is_debug()) {
        fprintf(stderr, "[HYBRIS_EGL] resized xwin=0x%lx -> %dx%d\n",
                (unsigned long)ws->xwin, ws->pbuf_w, ws->pbuf_h);
    }
}

static void present_sync_fallback(WinSurf *ws, int W, int H, int prev_read_fb, double t0) {
    if (!ws->sync_xbuf.img || ws->sync_xbuf.img->width != W || ws->sync_xbuf.img->height != H) {
        alloc_xbuf(shared_xdisp, ws->xvis_id, ws->xdepth, W, H, &ws->sync_xbuf);
    }
    size_t rsz = (size_t)W * (size_t)H * 4;
    if (ws->readbuf_sz < rsz) {
        free(ws->readbuf);
        ws->readbuf = (uint8_t *)malloc(rsz);
        ws->readbuf_sz = ws->readbuf ? rsz : 0;
    }
    if (!ws->sync_xbuf.img || !ws->readbuf) return;

    int use_bgra = check_bgra_support();
    unsigned int fmt = use_bgra ? GL_BGRA_EXT : GL_RGBA;
    pglReadPixels(0, 0, W, H, fmt, GL_UNSIGNED_BYTE, ws->readbuf);

    double t1 = is_debug() ? now_ms() : 0.0;
    SwizJob job;
    job.src = ws->readbuf;
    job.dst_base = (uint8_t *)ws->sync_xbuf.img->data;
    job.pw = W;
    job.ph = H;
    job.dst_stride = ws->sync_xbuf.img->bytes_per_line;
    job.already_bgra = use_bgra;
    run_parallel_flip(&job);

    double t2 = is_debug() ? now_ms() : 0.0;
    if (ws->sync_xbuf.use_shm && pXShmPutImage) {
        pXShmPutImage(shared_xdisp, (Drawable)ws->xwin, ws->sync_gc, ws->sync_xbuf.img,
                      0, 0, 0, 0, (unsigned int)W, (unsigned int)H, 0);
    } else if (pXPutImage) {
        pXPutImage(shared_xdisp, (Drawable)ws->xwin, ws->sync_gc, ws->sync_xbuf.img,
                   0, 0, 0, 0, (unsigned int)W, (unsigned int)H);
    }
    if (pXFlush) pXFlush(shared_xdisp);

    ws->frame_cnt++;
    if (is_debug() && (ws->frame_cnt <= 5 || ws->frame_cnt % 30 == 0)) {
        double t3 = now_ms();
        fprintf(stderr, "[HYBRIS_EGL] sync#%d fb=%d %dx%d bgra=%d read=%.1fms copy=%.1fms tot=%.1fms\n",
                ws->frame_cnt, prev_read_fb, W, H, use_bgra, t1 - t0, t2 - t1, t3 - t0);
    }
}

static void present_frame(WinSurf *ws) {
    if (!ws || !shared_xdisp) return;
    init_gles();
    if (!pglReadPixels) return;

    int W = ws->pbuf_w;
    int H = ws->pbuf_h;
    if (W <= 0 || H <= 0) return;

    double t0 = is_debug() ? now_ms() : 0.0;

    typedef EGLSurface (*gcs_t)(EGLint);
    typedef EGLContext (*gcc_t)(void);
    typedef EGLBoolean (*mc_t)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
    static gcs_t real_gcs = NULL;
    static gcc_t real_gcc = NULL;
    static mc_t real_mc = NULL;
    if (!real_gcs) real_gcs = (gcs_t)resolve("eglGetCurrentSurface");
    if (!real_gcc) real_gcc = (gcc_t)resolve("eglGetCurrentContext");
    if (!real_mc) real_mc = (mc_t)resolve("eglMakeCurrent");

    EGLSurface prev_draw = real_gcs ? real_gcs(EGL_DRAW) : EGL_NO_SURFACE;
    EGLSurface prev_read = real_gcs ? real_gcs(EGL_READ) : EGL_NO_SURFACE;
    EGLContext cur_ctx = real_gcc ? real_gcc() : EGL_NO_CONTEXT;
    int rebound_read = 0;
    if (cur_ctx != EGL_NO_CONTEXT && prev_read != ws->pbuf && real_mc) {
        if (real_mc(ws->dpy, prev_draw, ws->pbuf, cur_ctx)) rebound_read = 1;
    }

    if (ws->async_active && ws->owner_ctx != cur_ctx) {
        teardown_async_presenter(ws);
    }
    if (!ws->async_active && !ws->async_disabled && cur_ctx != EGL_NO_CONTEXT) {
        init_async_presenter(ws, cur_ctx, W, H);
    }

    int prev_read_fb = 0, prev_pbo = 0;
    int prev_align = 4, prev_rowlen = 0, prev_skip_rows = 0, prev_skip_pixels = 0;
    if (pglGetIntegerv) {
        pglGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prev_read_fb);
        pglGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &prev_pbo);
        pglGetIntegerv(GL_PACK_ALIGNMENT, &prev_align);
        pglGetIntegerv(GL_PACK_ROW_LENGTH, &prev_rowlen);
        pglGetIntegerv(GL_PACK_SKIP_ROWS, &prev_skip_rows);
        pglGetIntegerv(GL_PACK_SKIP_PIXELS, &prev_skip_pixels);
    }
    if (prev_read_fb != 0 && pglBindFramebuffer) pglBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    if (pglPixelStorei) {
        pglPixelStorei(GL_PACK_ALIGNMENT, 4);
        pglPixelStorei(GL_PACK_ROW_LENGTH, 0);
        pglPixelStorei(GL_PACK_SKIP_ROWS, 0);
        pglPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    }

    if (ws->async_active) {
        int slot = ws->prod_slot;
        size_t need_sz = (size_t)W * (size_t)H * 4;

        pthread_mutex_lock(&ws->p_mu);
        while (ws->slot_ready[slot]) pthread_cond_wait(&ws->p_cv, &ws->p_mu);
        pthread_mutex_unlock(&ws->p_mu);

        pglBindBuffer(GL_PIXEL_PACK_BUFFER, ws->pbo[slot]);
        if (need_sz > ws->pbo_sz) {
            pthread_mutex_lock(&ws->p_mu);
            for (int i = 0; i < NUM_PBO_SLOTS; i++) {
                while (ws->slot_ready[i]) pthread_cond_wait(&ws->p_cv, &ws->p_mu);
            }
            pthread_mutex_unlock(&ws->p_mu);
            for (int i = 0; i < NUM_PBO_SLOTS; i++) {
                pglBindBuffer(GL_PIXEL_PACK_BUFFER, ws->pbo[i]);
                pglBufferData(GL_PIXEL_PACK_BUFFER, (ptrdiff_t)need_sz, NULL, GL_STREAM_READ);
            }
            ws->pbo_sz = need_sz;
            pglBindBuffer(GL_PIXEL_PACK_BUFFER, ws->pbo[slot]);
        }

        unsigned int fmt = ws->use_bgra ? GL_BGRA_EXT : GL_RGBA;
        pglReadPixels(0, 0, W, H, fmt, GL_UNSIGNED_BYTE, 0);
        pglBindBuffer(GL_PIXEL_PACK_BUFFER, (unsigned int)prev_pbo);

        EGLSync sy = peglCreateSyncKHR(ws->dpy, EGL_SYNC_FENCE_KHR, NULL);
        pglFlush();

        if (pglPixelStorei) {
            pglPixelStorei(GL_PACK_ALIGNMENT, prev_align);
            pglPixelStorei(GL_PACK_ROW_LENGTH, prev_rowlen);
            pglPixelStorei(GL_PACK_SKIP_ROWS, prev_skip_rows);
            pglPixelStorei(GL_PACK_SKIP_PIXELS, prev_skip_pixels);
        }
        if (prev_read_fb != 0 && pglBindFramebuffer) pglBindFramebuffer(GL_READ_FRAMEBUFFER, (unsigned int)prev_read_fb);
        if (rebound_read && real_mc) real_mc(ws->dpy, prev_draw, prev_read, cur_ctx);

        double t_sub = is_debug() ? now_ms() : 0.0;
        pthread_mutex_lock(&ws->p_mu);
        ws->slot_sync[slot] = sy;
        ws->slot_W[slot] = W;
        ws->slot_H[slot] = H;
        ws->slot_fb[slot] = prev_read_fb;
        ws->slot_t0[slot] = t0;
        ws->slot_t_sub[slot] = t_sub;
        ws->slot_ready[slot] = 1;
        pthread_cond_broadcast(&ws->p_cv);
        pthread_mutex_unlock(&ws->p_mu);

        ws->prod_slot = (slot + 1) % NUM_PBO_SLOTS;
    } else {
        if (prev_pbo != 0 && pglBindBuffer) pglBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        present_sync_fallback(ws, W, H, prev_read_fb, t0);
        if (pglPixelStorei) {
            pglPixelStorei(GL_PACK_ALIGNMENT, prev_align);
            pglPixelStorei(GL_PACK_ROW_LENGTH, prev_rowlen);
            pglPixelStorei(GL_PACK_SKIP_ROWS, prev_skip_rows);
            pglPixelStorei(GL_PACK_SKIP_PIXELS, prev_skip_pixels);
        }
        if (prev_pbo != 0 && pglBindBuffer) pglBindBuffer(GL_PIXEL_PACK_BUFFER, (unsigned int)prev_pbo);
        if (prev_read_fb != 0 && pglBindFramebuffer) pglBindFramebuffer(GL_READ_FRAMEBUFFER, (unsigned int)prev_read_fb);
        if (rebound_read && real_mc) real_mc(ws->dpy, prev_draw, prev_read, cur_ctx);
    }

    /* Check if X11 window resized after presenting this frame so the next frame
     * renders at the updated window dimensions (maximize / screen rotation). */
    maybe_resize_pbuf_locked(ws);
}

static const char *cached_client_exts = NULL;

const char *eglQueryString(EGLDisplay dpy, EGLint name) {
    typedef const char *(*fn_t)(EGLDisplay, EGLint);
    static fn_t real_fn = NULL;
    if (!real_fn) real_fn = (fn_t)resolve("eglQueryString");
    const char *res = real_fn ? real_fn(dpy, name) : NULL;
    if (dpy == EGL_NO_DISPLAY && name == EGL_EXTENSIONS) {
        if (!cached_client_exts) {
            const char *base = res ? res : "";
            const char *extra = " EGL_EXT_platform_base EGL_MESA_platform_surfaceless EGL_EXT_device_base EGL_EXT_device_enumeration EGL_EXT_device_query EGL_EXT_platform_device EGL_KHR_platform_x11 EGL_EXT_platform_x11";
            size_t len = strlen(base) + strlen(extra) + 16;
            char *buf = (char *)malloc(len);
            if (buf) {
                snprintf(buf, len, "%s%s", base, extra);
                cached_client_exts = buf;
            }
        }
        return cached_client_exts ? cached_client_exts : res;
    }
    return res;
}

EGLBoolean eglQueryDevicesEXT(EGLint max_devices, EGLDeviceEXT *devices, EGLint *num_devices) {
    if (num_devices) *num_devices = 1;
    if (devices && max_devices >= 1) devices[0] = (EGLDeviceEXT)&fake_device_obj;
    return EGL_TRUE;
}

const char *eglQueryDeviceStringEXT(EGLDeviceEXT device, EGLint name) {
    if (name == EGL_EXTENSIONS) return "";
    return NULL;
}

EGLBoolean eglQueryDisplayAttribEXT(EGLDisplay dpy, EGLint attribute, EGLAttrib *value) {
    if (attribute == 0x322C && value) {
        *value = (EGLAttrib)&fake_device_obj;
        return EGL_TRUE;
    }
    return EGL_FALSE;
}

EGLDisplay eglGetDisplay(EGLNativeDisplayType display_id) {
    typedef EGLDisplay (*fn_t)(EGLNativeDisplayType);
    static fn_t real_fn = NULL;
    if (!real_fn) real_fn = (fn_t)resolve("eglGetDisplay");
    return real_fn ? real_fn(EGL_DEFAULT_DISPLAY) : EGL_NO_DISPLAY;
}

EGLDisplay eglGetPlatformDisplay(EGLenum platform, void *native_display, const EGLAttrib *attrib_list) {
    return eglGetDisplay(EGL_DEFAULT_DISPLAY);
}

EGLDisplay eglGetPlatformDisplayEXT(EGLenum platform, void *native_display, const EGLint *attrib_list) {
    return eglGetDisplay(EGL_DEFAULT_DISPLAY);
}

EGLBoolean eglInitialize(EGLDisplay dpy, EGLint *maj, EGLint *minv) {
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLint *, EGLint *);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglInitialize");
    init_x11();
    EGLBoolean r = f ? f(dpy, maj, minv) : 0;
    if (r) build_synth_configs(dpy);
    return r;
}

EGLBoolean eglGetConfigs(EGLDisplay dpy, EGLConfig *configs, EGLint config_size, EGLint *num_config) {
    if (num_synth_cfgs > 0) {
        if (!configs) {
            if (num_config) *num_config = num_synth_cfgs;
            return EGL_TRUE;
        }
        int n = num_synth_cfgs < config_size ? num_synth_cfgs : config_size;
        for (int i = 0; i < n; i++) configs[i] = (EGLConfig)&synth_cfgs[i];
        if (num_config) *num_config = n;
        return EGL_TRUE;
    }
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLConfig *, EGLint, EGLint *);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglGetConfigs");
    return f ? f(dpy, configs, config_size, num_config) : EGL_FALSE;
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attrib_list, EGLConfig *configs, EGLint config_size, EGLint *num_config) {
    if (num_synth_cfgs > 0) {
        EGLint want_vid = 0;
        if (attrib_list) {
            for (int i = 0; attrib_list[i] != EGL_NONE; i += 2) {
                if (attrib_list[i] == EGL_NATIVE_VISUAL_ID) want_vid = attrib_list[i + 1];
            }
        }
        int matched = 0;
        for (int i = 0; i < num_synth_cfgs; i++) {
            if (want_vid && (EGLint)synth_cfgs[i].vid != want_vid) continue;
            if (configs && matched < config_size) configs[matched] = (EGLConfig)&synth_cfgs[i];
            matched++;
        }
        if (num_config) *num_config = configs ? (matched < config_size ? matched : config_size) : matched;
        return EGL_TRUE;
    }
    typedef EGLBoolean (*fn_t)(EGLDisplay, const EGLint *, EGLConfig *, EGLint, EGLint *);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglChooseConfig");
    return f ? f(dpy, attrib_list, configs, config_size, num_config) : EGL_FALSE;
}

EGLBoolean eglGetConfigAttrib(EGLDisplay dpy, EGLConfig config, EGLint attribute, EGLint *value) {
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLConfig, EGLint, EGLint *);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglGetConfigAttrib");
    SynthCfg *sc = as_synth(config);
    EGLConfig rc = sc ? sc->real_cfg : config;
    if (sc && value) {
        if (attribute == EGL_CONFIG_ID) { *value = sc->config_id; return EGL_TRUE; }
        if (attribute == EGL_NATIVE_VISUAL_ID) { *value = (EGLint)sc->vid; return EGL_TRUE; }
    }
    EGLBoolean r = f ? f(dpy, rc, attribute, value) : EGL_FALSE;
    if (r && value && attribute == EGL_SURFACE_TYPE && (*value & EGL_PBUFFER_BIT)) {
        *value |= EGL_WINDOW_BIT;
    }
    return r;
}

EGLContext eglCreateContext(EGLDisplay dpy, EGLConfig config, EGLContext share_context, const EGLint *attrib_list) {
    typedef EGLContext (*fn_t)(EGLDisplay, EGLConfig, EGLContext, const EGLint *);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglCreateContext");
    return f ? f(dpy, unwrap_cfg(config), share_context, attrib_list) : NULL;
}

EGLBoolean eglDestroyContext(EGLDisplay dpy, EGLContext ctx) {
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLContext);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglDestroyContext");
    pthread_mutex_lock(&surf_mu);
    for (WinSurf *w = win_surfs; w; w = w->next) {
        if (w->async_active && w->owner_ctx == ctx) {
            teardown_async_presenter(w);
        }
    }
    pthread_mutex_unlock(&surf_mu);
    return f ? f(dpy, ctx) : EGL_FALSE;
}

EGLSurface eglCreatePbufferSurface(EGLDisplay dpy, EGLConfig config, const EGLint *attrib_list) {
    typedef EGLSurface (*fn_t)(EGLDisplay, EGLConfig, const EGLint *);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglCreatePbufferSurface");
    return f ? f(dpy, unwrap_cfg(config), attrib_list) : EGL_NO_SURFACE;
}

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig config, EGLNativeWindowType win, const EGLint *attrib_list) {
    typedef EGLSurface (*pbuf_t)(EGLDisplay, EGLConfig, const EGLint *);
    static pbuf_t real_pbuf = NULL;
    if (!real_pbuf) real_pbuf = (pbuf_t)resolve("eglCreatePbufferSurface");
    init_x11();
    int w = 1080, h = 2400, depth = 32;
    VisualID vid = 0;
    if (shared_xdisp && pXGetWindowAttributes && win) {
        XWindowAttributes attr;
        memset(&attr, 0, sizeof(attr));
        if (pXGetWindowAttributes(shared_xdisp, (Window)win, &attr)) {
            if (attr.width > 0) w = attr.width;
            if (attr.height > 0) h = attr.height;
            if (attr.visual) vid = attr.visual->visualid;
            depth = attr.depth;
        }
    }
    EGLConfig rc = unwrap_cfg(config);
    EGLint pattrs[] = { EGL_WIDTH, (EGLint)w, EGL_HEIGHT, (EGLint)h, EGL_NONE };
    EGLSurface s = real_pbuf ? real_pbuf(dpy, rc, pattrs) : EGL_NO_SURFACE;
    if (s != EGL_NO_SURFACE && shared_xdisp && win) {
        WinSurf *ws = (WinSurf *)calloc(1, sizeof(WinSurf));
        ws->magic = WINSURF_MAGIC;
        ws->pbuf = s;
        ws->dpy = dpy;
        ws->cfg = rc;
        ws->xwin = (Window)win;
        ws->xvis_id = vid;
        ws->xdepth = depth;
        ws->sync_gc = pXCreateGC(shared_xdisp, (Drawable)win, 0, NULL);
        ws->pbuf_w = w;
        ws->pbuf_h = h;
        pthread_mutex_init(&ws->p_mu, NULL);
        pthread_cond_init(&ws->p_cv, NULL);
        pthread_mutex_lock(&surf_mu);
        ws->next = win_surfs;
        win_surfs = ws;
        pthread_mutex_unlock(&surf_mu);
        return (EGLSurface)ws;
    }
    return s;
}

EGLSurface eglCreatePlatformWindowSurface(EGLDisplay dpy, EGLConfig config, void *native_window, const EGLAttrib *attrib_list) {
    EGLNativeWindowType win = native_window ? *(EGLNativeWindowType *)native_window : 0;
    return eglCreateWindowSurface(dpy, config, win, NULL);
}

EGLBoolean eglMakeCurrent(EGLDisplay dpy, EGLSurface draw, EGLSurface read, EGLContext ctx) {
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglMakeCurrent");
    pthread_mutex_lock(&surf_mu);
    EGLSurface rdraw = unwrap_surf_locked(draw);
    EGLSurface rread = unwrap_surf_locked(read);
    pthread_mutex_unlock(&surf_mu);
    return f ? f(dpy, rdraw, rread, ctx) : EGL_FALSE;
}

EGLSurface eglGetCurrentSurface(EGLint readdraw) {
    typedef EGLSurface (*fn_t)(EGLint);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglGetCurrentSurface");
    EGLSurface s = f ? f(readdraw) : EGL_NO_SURFACE;
    if (s != EGL_NO_SURFACE) {
        pthread_mutex_lock(&surf_mu);
        s = wrap_surf_locked(s);
        pthread_mutex_unlock(&surf_mu);
    }
    return s;
}

EGLBoolean eglDestroySurface(EGLDisplay dpy, EGLSurface surface) {
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLSurface);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglDestroySurface");
    EGLSurface real_s = surface;
    pthread_mutex_lock(&surf_mu);
    WinSurf **pp = &win_surfs;
    while (*pp) {
        if ((EGLSurface)(*pp) == surface || (*pp)->pbuf == surface) {
            WinSurf *ws = *pp;
            *pp = ws->next;
            real_s = ws->pbuf;
            teardown_async_presenter(ws);
            destroy_xbuf(shared_xdisp, &ws->sync_xbuf);
            if (ws->sync_gc && shared_xdisp && pXFreeGC) pXFreeGC(shared_xdisp, ws->sync_gc);
            free(ws->readbuf);
            pthread_cond_destroy(&ws->p_cv);
            pthread_mutex_destroy(&ws->p_mu);
            free(ws);
            break;
        }
        pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&surf_mu);
    return f ? f(dpy, real_s) : EGL_FALSE;
}

EGLBoolean eglQuerySurface(EGLDisplay dpy, EGLSurface surface, EGLint attribute, EGLint *value) {
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLSurface, EGLint, EGLint *);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglQuerySurface");
    EGLSurface real_s = surface;
    pthread_mutex_lock(&surf_mu);
    WinSurf *ws = find_winsurf_locked(surface);
    if (ws) {
        if (attribute == EGL_WIDTH || attribute == EGL_HEIGHT) {
            maybe_resize_pbuf_locked(ws);
            if (value) *value = (attribute == EGL_WIDTH) ? ws->pbuf_w : ws->pbuf_h;
            pthread_mutex_unlock(&surf_mu);
            return EGL_TRUE;
        }
        real_s = ws->pbuf;
    }
    pthread_mutex_unlock(&surf_mu);
    return f ? f(dpy, real_s, attribute, value) : EGL_FALSE;
}

EGLBoolean eglSurfaceAttrib(EGLDisplay dpy, EGLSurface surface, EGLint attribute, EGLint value) {
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLSurface, EGLint, EGLint);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglSurfaceAttrib");
    pthread_mutex_lock(&surf_mu);
    EGLSurface real_s = unwrap_surf_locked(surface);
    pthread_mutex_unlock(&surf_mu);
    return f ? f(dpy, real_s, attribute, value) : EGL_FALSE;
}

EGLBoolean eglSetDamageRegionKHR(EGLDisplay dpy, EGLSurface surface, EGLint *rects, EGLint n_rects) {
    pthread_mutex_lock(&surf_mu);
    WinSurf *ws = find_winsurf_locked(surface);
    pthread_mutex_unlock(&surf_mu);
    if (ws) return EGL_TRUE;
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLSurface, EGLint *, EGLint);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglSetDamageRegionKHR");
    return f ? f(dpy, surface, rects, n_rects) : EGL_FALSE;
}

EGLBoolean eglSwapBuffersWithDamageKHR(EGLDisplay dpy, EGLSurface surface, const EGLint *rects, EGLint n_rects) {
    pthread_mutex_lock(&surf_mu);
    WinSurf *ws = find_winsurf_locked(surface);
    if (ws && shared_xdisp) {
        present_frame(ws);
        pthread_mutex_unlock(&surf_mu);
        return EGL_TRUE;
    }
    pthread_mutex_unlock(&surf_mu);
    typedef EGLBoolean (*fn_t)(EGLDisplay, EGLSurface, const EGLint *, EGLint);
    static fn_t f = NULL;
    if (!f) f = (fn_t)resolve("eglSwapBuffersWithDamageKHR");
    return f ? f(dpy, surface, rects, n_rects) : EGL_FALSE;
}

EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    return eglSwapBuffersWithDamageKHR(dpy, surface, NULL, 0);
}

__eglMustCastToProperFunctionPointerType eglGetProcAddress(const char *procname) {
    if (procname) {
        if (strcmp(procname, "eglQueryString") == 0) return (__eglMustCastToProperFunctionPointerType)eglQueryString;
        if (strcmp(procname, "eglGetDisplay") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetDisplay;
        if (strcmp(procname, "eglGetPlatformDisplay") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetPlatformDisplay;
        if (strcmp(procname, "eglGetPlatformDisplayEXT") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetPlatformDisplayEXT;
        if (strcmp(procname, "eglQueryDevicesEXT") == 0) return (__eglMustCastToProperFunctionPointerType)eglQueryDevicesEXT;
        if (strcmp(procname, "eglQueryDeviceStringEXT") == 0) return (__eglMustCastToProperFunctionPointerType)eglQueryDeviceStringEXT;
        if (strcmp(procname, "eglQueryDisplayAttribEXT") == 0) return (__eglMustCastToProperFunctionPointerType)eglQueryDisplayAttribEXT;
        if (strcmp(procname, "eglInitialize") == 0) return (__eglMustCastToProperFunctionPointerType)eglInitialize;
        if (strcmp(procname, "eglGetConfigs") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetConfigs;
        if (strcmp(procname, "eglChooseConfig") == 0) return (__eglMustCastToProperFunctionPointerType)eglChooseConfig;
        if (strcmp(procname, "eglGetConfigAttrib") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetConfigAttrib;
        if (strcmp(procname, "eglCreateContext") == 0) return (__eglMustCastToProperFunctionPointerType)eglCreateContext;
        if (strcmp(procname, "eglDestroyContext") == 0) return (__eglMustCastToProperFunctionPointerType)eglDestroyContext;
        if (strcmp(procname, "eglCreatePbufferSurface") == 0) return (__eglMustCastToProperFunctionPointerType)eglCreatePbufferSurface;
        if (strcmp(procname, "eglCreateWindowSurface") == 0) return (__eglMustCastToProperFunctionPointerType)eglCreateWindowSurface;
        if (strcmp(procname, "eglCreatePlatformWindowSurface") == 0) return (__eglMustCastToProperFunctionPointerType)eglCreatePlatformWindowSurface;
        if (strcmp(procname, "eglMakeCurrent") == 0) return (__eglMustCastToProperFunctionPointerType)eglMakeCurrent;
        if (strcmp(procname, "eglGetCurrentSurface") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetCurrentSurface;
        if (strcmp(procname, "eglDestroySurface") == 0) return (__eglMustCastToProperFunctionPointerType)eglDestroySurface;
        if (strcmp(procname, "eglQuerySurface") == 0) return (__eglMustCastToProperFunctionPointerType)eglQuerySurface;
        if (strcmp(procname, "eglSurfaceAttrib") == 0) return (__eglMustCastToProperFunctionPointerType)eglSurfaceAttrib;
        if (strcmp(procname, "eglSwapBuffers") == 0) return (__eglMustCastToProperFunctionPointerType)eglSwapBuffers;
        if (strcmp(procname, "eglSetDamageRegionKHR") == 0) return (__eglMustCastToProperFunctionPointerType)eglSetDamageRegionKHR;
        if (strcmp(procname, "eglSwapBuffersWithDamageKHR") == 0) return (__eglMustCastToProperFunctionPointerType)eglSwapBuffersWithDamageKHR;
        if (strcmp(procname, "eglSwapBuffersWithDamageEXT") == 0) return (__eglMustCastToProperFunctionPointerType)eglSwapBuffersWithDamageKHR;
    }
    typedef __eglMustCastToProperFunctionPointerType (*fn_t)(const char *);
    static fn_t real_fn = NULL;
    if (!real_fn) real_fn = (fn_t)resolve("eglGetProcAddress");
    __eglMustCastToProperFunctionPointerType p = real_fn ? real_fn(procname) : NULL;
    if (!p && procname) p = (__eglMustCastToProperFunctionPointerType)resolve(procname);
    return p;
}

#define FWD0(ret, name) ret name(void) { typedef ret (*fn_t)(void); static fn_t f=NULL; if(!f) f=(fn_t)resolve(#name); return f ? f() : (ret)0; }
#define FWD1(ret, name, t1) ret name(t1 a1) { typedef ret (*fn_t)(t1); static fn_t f=NULL; if(!f) f=(fn_t)resolve(#name); return f ? f(a1) : (ret)0; }
#define FWD2(ret, name, t1, t2) ret name(t1 a1, t2 a2) { typedef ret (*fn_t)(t1,t2); static fn_t f=NULL; if(!f) f=(fn_t)resolve(#name); return f ? f(a1,a2) : (ret)0; }
#define FWD3(ret, name, t1, t2, t3) ret name(t1 a1, t2 a2, t3 a3) { typedef ret (*fn_t)(t1,t2,t3); static fn_t f=NULL; if(!f) f=(fn_t)resolve(#name); return f ? f(a1,a2,a3) : (ret)0; }
#define FWD4(ret, name, t1, t2, t3, t4) ret name(t1 a1, t2 a2, t3 a3, t4 a4) { typedef ret (*fn_t)(t1,t2,t3,t4); static fn_t f=NULL; if(!f) f=(fn_t)resolve(#name); return f ? f(a1,a2,a3,a4) : (ret)0; }
#define FWD5(ret, name, t1, t2, t3, t4, t5) ret name(t1 a1, t2 a2, t3 a3, t4 a4, t5 a5) { typedef ret (*fn_t)(t1,t2,t3,t4,t5); static fn_t f=NULL; if(!f) f=(fn_t)resolve(#name); return f ? f(a1,a2,a3,a4,a5) : (ret)0; }

FWD0(EGLint, eglGetError)
FWD0(EGLenum, eglQueryAPI)
FWD0(EGLBoolean, eglWaitClient)
FWD0(EGLBoolean, eglWaitGL)
FWD0(EGLBoolean, eglReleaseThread)
FWD0(EGLContext, eglGetCurrentContext)
FWD0(EGLDisplay, eglGetCurrentDisplay)
FWD1(EGLBoolean, eglBindAPI, EGLenum)
FWD1(EGLBoolean, eglWaitNative, EGLint)
FWD1(EGLBoolean, eglTerminate, EGLDisplay)
FWD2(EGLBoolean, eglSwapInterval, EGLDisplay, EGLint)
FWD2(EGLBoolean, eglDestroyImage, EGLDisplay, EGLImage)
FWD2(EGLBoolean, eglDestroySync, EGLDisplay, EGLSync)
FWD3(EGLBoolean, eglBindTexImage, EGLDisplay, EGLSurface, EGLint)
FWD3(EGLBoolean, eglReleaseTexImage, EGLDisplay, EGLSurface, EGLint)
FWD3(EGLBoolean, eglCopyBuffers, EGLDisplay, EGLSurface, EGLNativePixmapType)
FWD3(EGLSync, eglCreateSync, EGLDisplay, EGLenum, const EGLAttrib *)
FWD3(EGLBoolean, eglWaitSync, EGLDisplay, EGLSync, EGLint)
FWD4(EGLSurface, eglCreatePixmapSurface, EGLDisplay, EGLConfig, EGLNativePixmapType, const EGLint *)
FWD4(EGLSurface, eglCreatePlatformPixmapSurface, EGLDisplay, EGLConfig, void *, const EGLAttrib *)
FWD4(EGLBoolean, eglQueryContext, EGLDisplay, EGLContext, EGLint, EGLint *)
FWD4(EGLint, eglClientWaitSync, EGLDisplay, EGLSync, EGLint, EGLTime)
FWD4(EGLBoolean, eglGetSyncAttrib, EGLDisplay, EGLSync, EGLint, EGLAttrib *)
FWD5(EGLSurface, eglCreatePbufferFromClientBuffer, EGLDisplay, EGLenum, EGLClientBuffer, EGLConfig, const EGLint *)
FWD5(EGLImage, eglCreateImage, EGLDisplay, EGLContext, EGLenum, EGLClientBuffer, const EGLAttrib *)
