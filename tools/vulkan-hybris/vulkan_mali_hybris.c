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

/* ---- Minimal Vulkan 1.1 + WSI types ---- */
typedef int32_t VkResult;
typedef uint32_t VkFlags;
typedef uint32_t VkBool32;
typedef uint64_t VkDeviceSize;
typedef void *VkInstance;
typedef void *VkPhysicalDevice;
typedef void *VkDevice;
typedef void *VkQueue;
typedef void *VkCommandBuffer;
typedef uint64_t VkSurfaceKHR;
typedef uint64_t VkSwapchainKHR;
typedef uint64_t VkImage;
typedef uint64_t VkBuffer;
typedef uint64_t VkDeviceMemory;
typedef uint64_t VkSemaphore;
typedef uint64_t VkFence;
typedef uint64_t VkCommandPool;
typedef void (*PFN_vkVoidFunction)(void);

#define VK_SUCCESS 0
#define VK_SUBOPTIMAL_KHR 1000001003
#define VK_ERROR_OUT_OF_HOST_MEMORY (-1)
#define VK_ERROR_OUT_OF_DEVICE_MEMORY (-2)
#define VK_ERROR_INITIALIZATION_FAILED (-3)
#define VK_ERROR_EXTENSION_NOT_PRESENT (-7)
#define VK_ERROR_INCOMPATIBLE_DRIVER (-9)
#define VK_ERROR_OUT_OF_DATE_KHR (-1000001004)
#define VK_TRUE 1u
#define VK_FALSE 0u
#define VK_NULL_HANDLE 0ULL
#define VK_QUEUE_FAMILY_IGNORED (~0u)

#define VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO 1
#define VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO 3
#define VK_STRUCTURE_TYPE_SUBMIT_INFO 4
#define VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO 5
#define VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE 6
#define VK_STRUCTURE_TYPE_FENCE_CREATE_INFO 8
#define VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO 12
#define VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO 14
#define VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO 39
#define VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO 40
#define VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO 42
#define VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER 45

#define VK_FORMAT_R8G8B8A8_UNORM 37
#define VK_FORMAT_R8G8B8A8_SRGB 43
#define VK_FORMAT_B8G8R8A8_UNORM 44
#define VK_FORMAT_B8G8R8A8_SRGB 50
#define VK_COLOR_SPACE_SRGB_NONLINEAR_KHR 0

#define VK_IMAGE_TYPE_2D 1
#define VK_IMAGE_TILING_OPTIMAL 0
#define VK_IMAGE_USAGE_TRANSFER_SRC_BIT 0x00000001
#define VK_IMAGE_USAGE_TRANSFER_DST_BIT 0x00000002
#define VK_IMAGE_USAGE_SAMPLED_BIT 0x00000004
#define VK_IMAGE_USAGE_STORAGE_BIT 0x00000008
#define VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT 0x00000010
#define VK_SHARING_MODE_EXCLUSIVE 0
#define VK_IMAGE_LAYOUT_UNDEFINED 0
#define VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL 6
#define VK_IMAGE_LAYOUT_PRESENT_SRC_KHR 1000001002
#define VK_SAMPLE_COUNT_1_BIT 1
#define VK_IMAGE_ASPECT_COLOR_BIT 1

#define VK_BUFFER_USAGE_TRANSFER_DST_BIT 0x00000002
#define VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT 0x00000001
#define VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT 0x00000002
#define VK_MEMORY_PROPERTY_HOST_COHERENT_BIT 0x00000004
#define VK_MEMORY_PROPERTY_HOST_CACHED_BIT 0x00000008

#define VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT 0x00000002
#define VK_COMMAND_BUFFER_LEVEL_PRIMARY 0
#define VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT 0x00000001
#define VK_PIPELINE_STAGE_TRANSFER_BIT 0x00001000
#define VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT 0x00002000
#define VK_PIPELINE_STAGE_ALL_COMMANDS_BIT 0x00010000
#define VK_ACCESS_TRANSFER_READ_BIT 0x00000800
#define VK_ACCESS_MEMORY_READ_BIT 0x00008000
#define VK_ACCESS_MEMORY_WRITE_BIT 0x00010000

#define VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR 0x00000001
#define VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR 0x00000001
#define VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR 0x00000008
#define VK_PRESENT_MODE_IMMEDIATE_KHR 0
#define VK_PRESENT_MODE_MAILBOX_KHR 1
#define VK_PRESENT_MODE_FIFO_KHR 2
#define VK_PRESENT_MODE_FIFO_RELAXED_KHR 3

#define MAX_SWAPCHAIN_IMAGES 4

typedef struct { uint32_t width, height; } VkExtent2D;
typedef struct { uint32_t width, height, depth; } VkExtent3D;
typedef struct { int32_t x, y, z; } VkOffset3D;
typedef struct { int32_t x, y; } VkOffset2D;
typedef struct { VkOffset2D offset; VkExtent2D extent; } VkRect2D;

typedef struct {
    char extensionName[256];
    uint32_t specVersion;
} VkExtensionProperties;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    const void *pApplicationInfo;
    uint32_t enabledLayerCount;
    const char *const *ppEnabledLayerNames;
    uint32_t enabledExtensionCount;
    const char *const *ppEnabledExtensionNames;
} VkInstanceCreateInfo;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    uint32_t queueFamilyIndex;
    uint32_t queueCount;
    const float *pQueuePriorities;
} VkDeviceQueueCreateInfo;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    uint32_t queueCreateInfoCount;
    const VkDeviceQueueCreateInfo *pQueueCreateInfos;
    uint32_t enabledLayerCount;
    const char *const *ppEnabledLayerNames;
    uint32_t enabledExtensionCount;
    const char *const *ppEnabledExtensionNames;
    const void *pEnabledFeatures;
} VkDeviceCreateInfo;

typedef struct {
    uint32_t propertyFlags;
    uint32_t heapIndex;
} VkMemoryType;

typedef struct {
    VkDeviceSize size;
    VkFlags flags;
} VkMemoryHeap;

typedef struct {
    uint32_t memoryTypeCount;
    VkMemoryType memoryTypes[32];
    uint32_t memoryHeapCount;
    VkMemoryHeap memoryHeaps[16];
} VkPhysicalDeviceMemoryProperties;

typedef struct {
    VkDeviceSize size;
    VkDeviceSize alignment;
    uint32_t memoryTypeBits;
} VkMemoryRequirements;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkDeviceSize allocationSize;
    uint32_t memoryTypeIndex;
} VkMemoryAllocateInfo;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkDeviceMemory memory;
    VkDeviceSize offset;
    VkDeviceSize size;
} VkMappedMemoryRange;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    uint32_t imageType;
    uint32_t format;
    VkExtent3D extent;
    uint32_t mipLevels;
    uint32_t arrayLayers;
    uint32_t samples;
    uint32_t tiling;
    VkFlags usage;
    uint32_t sharingMode;
    uint32_t queueFamilyIndexCount;
    const uint32_t *pQueueFamilyIndices;
    uint32_t initialLayout;
} VkImageCreateInfo;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    VkDeviceSize size;
    VkFlags usage;
    uint32_t sharingMode;
    uint32_t queueFamilyIndexCount;
    const uint32_t *pQueueFamilyIndices;
} VkBufferCreateInfo;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    uint32_t queueFamilyIndex;
} VkCommandPoolCreateInfo;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkCommandPool commandPool;
    uint32_t level;
    uint32_t commandBufferCount;
} VkCommandBufferAllocateInfo;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    const void *pInheritanceInfo;
} VkCommandBufferBeginInfo;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
} VkFenceCreateInfo;

typedef struct {
    uint32_t aspectMask;
    uint32_t baseMipLevel;
    uint32_t levelCount;
    uint32_t baseArrayLayer;
    uint32_t layerCount;
} VkImageSubresourceRange;

typedef struct {
    uint32_t aspectMask;
    uint32_t mipLevel;
    uint32_t baseArrayLayer;
    uint32_t layerCount;
} VkImageSubresourceLayers;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags srcAccessMask;
    VkFlags dstAccessMask;
    uint32_t oldLayout;
    uint32_t newLayout;
    uint32_t srcQueueFamilyIndex;
    uint32_t dstQueueFamilyIndex;
    VkImage image;
    VkImageSubresourceRange subresourceRange;
} VkImageMemoryBarrier;

typedef struct {
    VkDeviceSize bufferOffset;
    uint32_t bufferRowLength;
    uint32_t bufferImageHeight;
    VkImageSubresourceLayers imageSubresource;
    VkOffset3D imageOffset;
    VkExtent3D imageExtent;
} VkBufferImageCopy;

typedef struct {
    uint32_t sType;
    const void *pNext;
    uint32_t waitSemaphoreCount;
    const VkSemaphore *pWaitSemaphores;
    const VkFlags *pWaitDstStageMask;
    uint32_t commandBufferCount;
    const VkCommandBuffer *pCommandBuffers;
    uint32_t signalSemaphoreCount;
    const VkSemaphore *pSignalSemaphores;
} VkSubmitInfo;

/* Khronos vk_icd.h WSI surface layouts */
typedef enum {
    VK_ICD_WSI_PLATFORM_MIR = 0,
    VK_ICD_WSI_PLATFORM_WAYLAND = 1,
    VK_ICD_WSI_PLATFORM_WIN32 = 2,
    VK_ICD_WSI_PLATFORM_XCB = 3,
    VK_ICD_WSI_PLATFORM_XLIB = 4,
    VK_ICD_WSI_PLATFORM_ANDROID = 5
} VkIcdWsiPlatform;

typedef struct {
    VkIcdWsiPlatform platform;
} VkIcdSurfaceBase;

typedef struct {
    VkIcdSurfaceBase base;
    void *dpy;
    unsigned long window;
} VkIcdSurfaceXlib;

typedef struct {
    VkIcdSurfaceBase base;
    void *connection;
    uint32_t window;
} VkIcdSurfaceXcb;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    void *dpy;
    unsigned long window;
} VkXlibSurfaceCreateInfoKHR;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    void *connection;
    uint32_t window;
} VkXcbSurfaceCreateInfoKHR;

typedef struct {
    uint32_t minImageCount;
    uint32_t maxImageCount;
    VkExtent2D currentExtent;
    VkExtent2D minImageExtent;
    VkExtent2D maxImageExtent;
    uint32_t maxImageArrayLayers;
    VkFlags supportedTransforms;
    uint32_t currentTransform;
    VkFlags supportedCompositeAlpha;
    VkFlags supportedUsageFlags;
} VkSurfaceCapabilitiesKHR;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkSurfaceCapabilitiesKHR surfaceCapabilities;
} VkSurfaceCapabilities2KHR;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkSurfaceKHR surface;
} VkPhysicalDeviceSurfaceInfo2KHR;

typedef struct {
    uint32_t format;
    uint32_t colorSpace;
} VkSurfaceFormatKHR;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkSurfaceFormatKHR surfaceFormat;
} VkSurfaceFormat2KHR;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkFlags flags;
    VkSurfaceKHR surface;
    uint32_t minImageCount;
    uint32_t imageFormat;
    uint32_t imageColorSpace;
    VkExtent2D imageExtent;
    uint32_t imageArrayLayers;
    VkFlags imageUsage;
    uint32_t imageSharingMode;
    uint32_t queueFamilyIndexCount;
    const uint32_t *pQueueFamilyIndices;
    uint32_t preTransform;
    uint32_t compositeAlpha;
    uint32_t presentMode;
    VkBool32 clipped;
    VkSwapchainKHR oldSwapchain;
} VkSwapchainCreateInfoKHR;

typedef struct {
    uint32_t sType;
    const void *pNext;
    uint32_t waitSemaphoreCount;
    const VkSemaphore *pWaitSemaphores;
    uint32_t swapchainCount;
    const VkSwapchainKHR *pSwapchains;
    const uint32_t *pImageIndices;
    VkResult *pResults;
} VkPresentInfoKHR;

typedef struct {
    uint32_t sType;
    const void *pNext;
    VkSwapchainKHR swapchain;
    uint64_t timeout;
    VkSemaphore semaphore;
    VkFence fence;
    uint32_t deviceMask;
} VkAcquireNextImageInfoKHR;

typedef struct {
    uint32_t sType;
    const void *pNext;
    uint32_t presentMask[32];
    VkFlags modes;
} VkDeviceGroupPresentCapabilitiesKHR;

/* Android hwvulkan.h */
struct hw_module_t;
struct hw_device_t;
struct hw_module_methods_t {
    int (*open)(const struct hw_module_t *module, const char *id, struct hw_device_t **device);
};
struct hw_module_t {
    uint32_t tag;
    uint16_t module_api_version;
    uint16_t hal_api_version;
    const char *id;
    const char *name;
    const char *author;
    struct hw_module_methods_t *methods;
    void *dso;
    uint64_t reserved[25];
};
struct hw_device_t {
    uint32_t tag;
    uint32_t version;
    struct hw_module_t *module;
    uint64_t reserved[12];
    int (*close)(struct hw_device_t *device);
};
typedef struct {
    struct hw_device_t common;
    VkResult (*EnumerateInstanceExtensionProperties)(const char *, uint32_t *, VkExtensionProperties *);
    VkResult (*CreateInstance)(const VkInstanceCreateInfo *, const void *, VkInstance *);
    PFN_vkVoidFunction (*GetInstanceProcAddr)(VkInstance, const char *);
} hwvulkan_device_t;

/* ---- X11 / XShm minimal definitions ---- */
typedef unsigned long XID;
typedef XID Window;
typedef XID Drawable;
typedef void Display;
typedef void *GC;
typedef struct {
    void *ext_data;
    unsigned long visualid;
    int c_class;
    unsigned long red_mask, green_mask, blue_mask;
    int bits_per_rgb, map_entries;
} Visual;
typedef struct {
    int x, y, width, height, border_width, depth;
    Visual *visual;
    Window root;
    int c_class, bit_gravity, win_gravity, backing_store;
    unsigned long backing_planes, backing_pixel;
    int save_under;
    XID colormap;
    int map_installed, map_state;
    long all_event_masks, your_event_mask, do_not_propagate_mask;
    int override_redirect;
    void *screen;
} XWindowAttributes;
typedef struct {
    int width, height, xoffset, format;
    char *data;
    int byte_order, bitmap_unit, bitmap_bit_order, bitmap_pad, depth, bytes_per_line, bits_per_pixel;
    unsigned long red_mask, green_mask, blue_mask;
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

static void *x11_handle = NULL;
static void *xext_handle = NULL;
static Display *query_xdisp = NULL;
static pthread_mutex_t x11_mu = PTHREAD_MUTEX_INITIALIZER;

static int (*pXInitThreads)(void) = NULL;
static Display *(*pXOpenDisplay)(const char *) = NULL;
static int (*pXCloseDisplay)(Display *) = NULL;
static int (*pXDefaultScreen)(Display *) = NULL;
static Visual *(*pXDefaultVisual)(Display *, int) = NULL;
static int (*pXDefaultDepth)(Display *, int) = NULL;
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

static void init_x11(void) {
    pthread_mutex_lock(&x11_mu);
    if (!x11_handle) {
        x11_handle = dlopen("libX11.so.6", RTLD_LAZY | RTLD_LOCAL);
        if (x11_handle) {
            pXInitThreads = dlsym(x11_handle, "XInitThreads");
            if (pXInitThreads) pXInitThreads();
            pXOpenDisplay = dlsym(x11_handle, "XOpenDisplay");
            pXCloseDisplay = dlsym(x11_handle, "XCloseDisplay");
            pXDefaultScreen = dlsym(x11_handle, "XDefaultScreen");
            pXDefaultVisual = dlsym(x11_handle, "XDefaultVisual");
            pXDefaultDepth = dlsym(x11_handle, "XDefaultDepth");
            pXGetWindowAttributes = dlsym(x11_handle, "XGetWindowAttributes");
            pXCreateGC = dlsym(x11_handle, "XCreateGC");
            pXFreeGC = dlsym(x11_handle, "XFreeGC");
            pXFlush = dlsym(x11_handle, "XFlush");
            pXSync = dlsym(x11_handle, "XSync");
            pXPutImage = dlsym(x11_handle, "XPutImage");
            pXCreateImage = dlsym(x11_handle, "XCreateImage");
        }
        xext_handle = dlopen("libXext.so.6", RTLD_LAZY | RTLD_LOCAL);
        if (xext_handle) {
            pXShmQueryExtension = dlsym(xext_handle, "XShmQueryExtension");
            pXShmCreateImage = dlsym(xext_handle, "XShmCreateImage");
            pXShmAttach = dlsym(xext_handle, "XShmAttach");
            pXShmDetach = dlsym(xext_handle, "XShmDetach");
            pXShmPutImage = dlsym(xext_handle, "XShmPutImage");
        }
    }
    if (!query_xdisp && pXOpenDisplay) {
        const char *disp = getenv("DISPLAY");
        if (disp && disp[0]) query_xdisp = pXOpenDisplay(NULL);
    }
    pthread_mutex_unlock(&x11_mu);
}

static Window surface_get_xwin(VkSurfaceKHR surf) {
    if (!surf) return 0;
    VkIcdSurfaceBase *base = (VkIcdSurfaceBase *)(uintptr_t)surf;
    if (base->platform == VK_ICD_WSI_PLATFORM_XLIB) {
        return ((VkIcdSurfaceXlib *)base)->window;
    }
    if (base->platform == VK_ICD_WSI_PLATFORM_XCB) {
        return (Window)((VkIcdSurfaceXcb *)base)->window;
    }
    return 0;
}

static void query_xwin_size(Window win, uint32_t *w_out, uint32_t *h_out) {
    *w_out = 1080;
    *h_out = 2400;
    init_x11();
    if (!win) return;
    pthread_mutex_lock(&x11_mu);
    if (query_xdisp && pXGetWindowAttributes) {
        XWindowAttributes attr;
        memset(&attr, 0, sizeof(attr));
        if (pXGetWindowAttributes(query_xdisp, win, &attr) && attr.width > 0 && attr.height > 0) {
            *w_out = (uint32_t)attr.width;
            *h_out = (uint32_t)attr.height;
        }
    }
    pthread_mutex_unlock(&x11_mu);
}

/* ---- Global Mali HAL loader ---- */
static pthread_mutex_t hal_mu = PTHREAD_MUTEX_INITIALIZER;
static hwvulkan_device_t *mali_vkdev = NULL;

static int init_mali_hal(void) {
    pthread_mutex_lock(&hal_mu);
    if (mali_vkdev) {
        pthread_mutex_unlock(&hal_mu);
        return 1;
    }
    if (!getenv("HYBRIS_LD_LIBRARY_PATH")) {
        setenv("HYBRIS_LD_LIBRARY_PATH",
               "/system/apex/com.android.i18n/lib64:/usr/share/halium-overlay/vendor/lib64:/vendor/lib64/egl:/vendor/lib64:/system/lib64",
               0);
    }
    void *hc = dlopen("/usr/lib/aarch64-linux-gnu/libhybris-common.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!hc) {
        pthread_mutex_unlock(&hal_mu);
        return 0;
    }
    void *(*a_dlopen)(const char *, int) = dlsym(hc, "android_dlopen");
    void *(*a_dlsym)(void *, const char *) = dlsym(hc, "android_dlsym");
    if (!a_dlopen || !a_dlsym) {
        pthread_mutex_unlock(&hal_mu);
        return 0;
    }
    void *mali = a_dlopen("/vendor/lib64/egl/libGLES_mali.so", RTLD_NOW);
    if (!mali) {
        pthread_mutex_unlock(&hal_mu);
        return 0;
    }
    struct hw_module_t *hmi = (struct hw_module_t *)a_dlsym(mali, "HMI");
    if (!hmi || !hmi->methods || !hmi->methods->open) {
        pthread_mutex_unlock(&hal_mu);
        return 0;
    }
    struct hw_device_t *dev = NULL;
    if (hmi->methods->open(hmi, "vk0", &dev) == 0 && dev) {
        mali_vkdev = (hwvulkan_device_t *)dev;
    }
    pthread_mutex_unlock(&hal_mu);
    return mali_vkdev != NULL;
}

/* ---- Tracked instances & devices ---- */
typedef struct InstEntry {
    VkInstance inst;
    VkPhysicalDevice phys_devs[4];
    uint32_t phys_count;
    VkResult (*pEnumPhys)(VkInstance, uint32_t *, VkPhysicalDevice *);
    void (*pGetMemProps)(VkPhysicalDevice, VkPhysicalDeviceMemoryProperties *);
    VkResult (*pEnumDevExts)(VkPhysicalDevice, const char *, uint32_t *, VkExtensionProperties *);
    VkResult (*pCreateDevice)(VkPhysicalDevice, const VkDeviceCreateInfo *, const void *, VkDevice *);
    PFN_vkVoidFunction (*pGDPA)(VkDevice, const char *);
    void (*pDestroyInst)(VkInstance, const void *);
    struct InstEntry *next;
} InstEntry;

typedef struct DevEntry {
    VkDevice dev;
    VkPhysicalDevice phys;
    VkInstance inst;
    uint32_t qfam;
    VkQueue default_queue;
    VkPhysicalDeviceMemoryProperties mem_props;

    PFN_vkVoidFunction (*pGDPA)(VkDevice, const char *);
    void (*pDestroyDevice)(VkDevice, const void *);
    void (*pGetDeviceQueue)(VkDevice, uint32_t, uint32_t, VkQueue *);
    VkResult (*pDeviceWaitIdle)(VkDevice);
    VkResult (*pCreateImage)(VkDevice, const VkImageCreateInfo *, const void *, VkImage *);
    void (*pDestroyImage)(VkDevice, VkImage, const void *);
    void (*pGetImageMemReqs)(VkDevice, VkImage, VkMemoryRequirements *);
    VkResult (*pBindImageMem)(VkDevice, VkImage, VkDeviceMemory, VkDeviceSize);
    VkResult (*pCreateBuffer)(VkDevice, const VkBufferCreateInfo *, const void *, VkBuffer *);
    void (*pDestroyBuffer)(VkDevice, VkBuffer, const void *);
    void (*pGetBufferMemReqs)(VkDevice, VkBuffer, VkMemoryRequirements *);
    VkResult (*pBindBufferMem)(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
    VkResult (*pAllocMem)(VkDevice, const VkMemoryAllocateInfo *, const void *, VkDeviceMemory *);
    void (*pFreeMem)(VkDevice, VkDeviceMemory, const void *);
    VkResult (*pMapMem)(VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void **);
    void (*pUnmapMem)(VkDevice, VkDeviceMemory);
    VkResult (*pInvalidateMem)(VkDevice, uint32_t, const VkMappedMemoryRange *);
    VkResult (*pCreateCmdPool)(VkDevice, const VkCommandPoolCreateInfo *, const void *, VkCommandPool *);
    void (*pDestroyCmdPool)(VkDevice, VkCommandPool, const void *);
    VkResult (*pAllocCmdBufs)(VkDevice, const VkCommandBufferAllocateInfo *, VkCommandBuffer *);
    VkResult (*pBeginCmdBuf)(VkCommandBuffer, const VkCommandBufferBeginInfo *);
    VkResult (*pEndCmdBuf)(VkCommandBuffer);
    void (*pCmdBarrier)(VkCommandBuffer, VkFlags, VkFlags, VkFlags, uint32_t, const void *, uint32_t, const void *, uint32_t, const VkImageMemoryBarrier *);
    void (*pCmdCopyImgToBuf)(VkCommandBuffer, VkImage, uint32_t, VkBuffer, uint32_t, const VkBufferImageCopy *);
    VkResult (*pCreateFence)(VkDevice, const VkFenceCreateInfo *, const void *, VkFence *);
    void (*pDestroyFence)(VkDevice, VkFence, const void *);
    VkResult (*pResetFences)(VkDevice, uint32_t, const VkFence *);
    VkResult (*pWaitForFences)(VkDevice, uint32_t, const VkFence *, VkBool32, uint64_t);
    VkResult (*pQueueSubmit)(VkQueue, uint32_t, const VkSubmitInfo *, VkFence);

    struct DevEntry *next;
} DevEntry;

static pthread_mutex_t state_mu = PTHREAD_MUTEX_INITIALIZER;
static InstEntry *inst_list = NULL;
static DevEntry *dev_list = NULL;

static InstEntry *find_inst_locked(VkInstance inst) {
    for (InstEntry *e = inst_list; e; e = e->next) if (e->inst == inst) return e;
    return NULL;
}

static InstEntry *find_inst_by_phys_locked(VkPhysicalDevice phys) {
    for (InstEntry *e = inst_list; e; e = e->next) {
        for (uint32_t i = 0; i < e->phys_count; i++) {
            if (e->phys_devs[i] == phys) return e;
        }
    }
    return inst_list;
}

static DevEntry *find_dev_locked(VkDevice dev) {
    for (DevEntry *e = dev_list; e; e = e->next) if (e->dev == dev) return e;
    return NULL;
}

static uint32_t pick_mem_type(const VkPhysicalDeviceMemoryProperties *mp, uint32_t bits, uint32_t req, uint32_t pref) {
    for (uint32_t i = 0; i < mp->memoryTypeCount; i++) {
        if ((bits & (1u << i)) && ((mp->memoryTypes[i].propertyFlags & (req | pref)) == (req | pref))) {
            return i;
        }
    }
    for (uint32_t i = 0; i < mp->memoryTypeCount; i++) {
        if ((bits & (1u << i)) && ((mp->memoryTypes[i].propertyFlags & req) == req)) {
            return i;
        }
    }
    return 0;
}

/* ---- X11 Swapchain + Async Present Thread ---- */
typedef struct {
    XImage *img;
    XShmSegmentInfo shminfo;
    int use_shm;
} XBuf;

typedef struct Swapchain {
    DevEntry *de;
    Window xwin;
    uint32_t width;
    uint32_t height;
    uint32_t format;
    int need_swizzle; /* 1 for RGBA -> X11 BGRA */
    uint32_t img_count;
    int staging_cached;

    VkCommandPool cmd_pool;
    VkImage images[MAX_SWAPCHAIN_IMAGES];
    VkDeviceMemory img_mem[MAX_SWAPCHAIN_IMAGES];
    VkBuffer staging_buf[MAX_SWAPCHAIN_IMAGES];
    VkDeviceMemory staging_mem[MAX_SWAPCHAIN_IMAGES];
    uint8_t *staging_ptr[MAX_SWAPCHAIN_IMAGES];
    VkDeviceSize staging_size;
    VkCommandBuffer cmds[MAX_SWAPCHAIN_IMAGES];
    VkFence fences[MAX_SWAPCHAIN_IMAGES];

    VkQueue present_queue;
    uint32_t next_acq;

    /* Async present queue */
    pthread_t th;
    int th_started;
    pthread_mutex_t mu;
    pthread_cond_t cv;
    int stop;
    int slot_busy[MAX_SWAPCHAIN_IMAGES];
    uint32_t ring[MAX_SWAPCHAIN_IMAGES + 1];
    uint32_t ring_head;
    uint32_t ring_tail;
} Swapchain;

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

static int alloc_xbuf(Display *xdisp, Window win, uint32_t w, uint32_t h, XBuf *xb) {
    destroy_xbuf(xdisp, xb);
    if (!xdisp || w == 0 || h == 0) return 0;
    int scr = pXDefaultScreen(xdisp);
    Visual *vis = pXDefaultVisual(xdisp, scr);
    int depth = pXDefaultDepth(xdisp, scr);
    if (win && pXGetWindowAttributes) {
        XWindowAttributes attr;
        memset(&attr, 0, sizeof(attr));
        if (pXGetWindowAttributes(xdisp, win, &attr) && attr.visual && attr.depth > 0) {
            vis = attr.visual;
            depth = attr.depth;
        }
    }
    if (pXShmQueryExtension && pXShmQueryExtension(xdisp) && pXShmCreateImage && pXShmAttach) {
        memset(&xb->shminfo, 0, sizeof(xb->shminfo));
        xb->shminfo.shmid = -1;
        XImage *img = pXShmCreateImage(xdisp, vis, (unsigned int)depth, 2, NULL, &xb->shminfo, w, h);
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
        xb->img = pXCreateImage(xdisp, vis, (unsigned int)depth, 2, 0, buf, w, h, 32, 0);
        xb->use_shm = 0;
    }
    return xb->img != NULL;
}

static inline void swizzle_rgba_to_bgra_row(const uint8_t *src, uint8_t *dst, uint32_t w) {
    const uint8x16_t mask = { 2, 1, 0, 3, 6, 5, 4, 7, 10, 9, 8, 11, 14, 13, 12, 15 };
    uint32_t x = 0;
    for (; x + 16 <= w; x += 16) {
        const uint8_t *s = src + x * 4;
        uint8_t *d = dst + x * 4;
        vst1q_u8(d, vqtbl1q_u8(vld1q_u8(s), mask));
        vst1q_u8(d + 16, vqtbl1q_u8(vld1q_u8(s + 16), mask));
        vst1q_u8(d + 32, vqtbl1q_u8(vld1q_u8(s + 32), mask));
        vst1q_u8(d + 48, vqtbl1q_u8(vld1q_u8(s + 48), mask));
    }
    for (; x + 4 <= w; x += 4) {
        vst1q_u8(dst + x * 4, vqtbl1q_u8(vld1q_u8(src + x * 4), mask));
    }
    for (; x < w; x++) {
        dst[x * 4 + 0] = src[x * 4 + 2];
        dst[x * 4 + 1] = src[x * 4 + 1];
        dst[x * 4 + 2] = src[x * 4 + 0];
        dst[x * 4 + 3] = src[x * 4 + 3];
    }
}

static void *sc_present_thread(void *arg) {
    Swapchain *sc = (Swapchain *)arg;
    DevEntry *de = sc->de;
    init_x11();

    Display *xdisp = pXOpenDisplay ? pXOpenDisplay(NULL) : NULL;
    GC gc = (xdisp && sc->xwin && pXCreateGC) ? pXCreateGC(xdisp, (Drawable)sc->xwin, 0, NULL) : NULL;
    XBuf xbufs[2];
    memset(xbufs, 0, sizeof(xbufs));
    if (xdisp && gc) {
        alloc_xbuf(xdisp, sc->xwin, sc->width, sc->height, &xbufs[0]);
        alloc_xbuf(xdisp, sc->xwin, sc->width, sc->height, &xbufs[1]);
    }
    int xb_idx = 0;

    for (;;) {
        pthread_mutex_lock(&sc->mu);
        while (sc->ring_head == sc->ring_tail && !sc->stop) {
            pthread_cond_wait(&sc->cv, &sc->mu);
        }
        if (sc->ring_head == sc->ring_tail && sc->stop) {
            pthread_mutex_unlock(&sc->mu);
            break;
        }
        uint32_t idx = sc->ring[sc->ring_head];
        sc->ring_head = (sc->ring_head + 1) % (MAX_SWAPCHAIN_IMAGES + 1);
        pthread_mutex_unlock(&sc->mu);

        de->pWaitForFences(de->dev, 1, &sc->fences[idx], VK_TRUE, 2000000000ULL);
        if (sc->staging_cached && de->pInvalidateMem) {
            VkMappedMemoryRange rng = { VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE, NULL, sc->staging_mem[idx], 0, ~0ULL };
            de->pInvalidateMem(de->dev, 1, &rng);
        }

        XBuf *xb = &xbufs[xb_idx];
        xb_idx ^= 1;
        if (xdisp && gc && xb->img && sc->staging_ptr[idx]) {
            const uint8_t *src = sc->staging_ptr[idx];
            uint8_t *dst = (uint8_t *)xb->img->data;
            size_t row_bytes = (size_t)sc->width * 4;
            size_t dst_stride = (size_t)xb->img->bytes_per_line;
            if (!sc->need_swizzle) {
                if (dst_stride == row_bytes) {
                    memcpy(dst, src, row_bytes * (size_t)sc->height);
                } else {
                    for (uint32_t y = 0; y < sc->height; y++) {
                        memcpy(dst + y * dst_stride, src + y * row_bytes, row_bytes);
                    }
                }
            } else {
                for (uint32_t y = 0; y < sc->height; y++) {
                    swizzle_rgba_to_bgra_row(src + y * row_bytes, dst + y * dst_stride, sc->width);
                }
            }
            if (xb->use_shm && pXShmPutImage) {
                pXShmPutImage(xdisp, (Drawable)sc->xwin, gc, xb->img,
                              0, 0, 0, 0, sc->width, sc->height, 0);
            } else if (pXPutImage) {
                pXPutImage(xdisp, (Drawable)sc->xwin, gc, xb->img,
                           0, 0, 0, 0, sc->width, sc->height);
            }
            if (pXFlush) pXFlush(xdisp);
        }

        pthread_mutex_lock(&sc->mu);
        sc->slot_busy[idx] = 0;
        pthread_cond_broadcast(&sc->cv);
        pthread_mutex_unlock(&sc->mu);
    }

    destroy_xbuf(xdisp, &xbufs[0]);
    destroy_xbuf(xdisp, &xbufs[1]);
    if (gc && xdisp && pXFreeGC) pXFreeGC(xdisp, gc);
    if (xdisp && pXCloseDisplay) pXCloseDisplay(xdisp);
    return NULL;
}

/* ---- Intercepted Vulkan WSI & Core Functions ---- */
static const VkExtensionProperties extra_inst_exts[] = {
    { "VK_KHR_surface", 25 },
    { "VK_KHR_xlib_surface", 6 },
    { "VK_KHR_xcb_surface", 6 },
    { "VK_KHR_get_surface_capabilities2", 1 }
};
static const VkExtensionProperties extra_dev_exts[] = {
    { "VK_KHR_swapchain", 70 }
};

static int is_our_inst_ext(const char *name) {
    if (!name) return 0;
    for (size_t i = 0; i < sizeof(extra_inst_exts) / sizeof(extra_inst_exts[0]); i++) {
        if (strcmp(name, extra_inst_exts[i].extensionName) == 0) return 1;
    }
    return 0;
}

static int is_our_dev_ext(const char *name) {
    if (!name) return 0;
    return strcmp(name, "VK_KHR_swapchain") == 0;
}

static VkResult icd_EnumerateInstanceExtensionProperties(const char *pLayerName, uint32_t *pCount, VkExtensionProperties *pProps) {
    if (!init_mali_hal()) return VK_ERROR_INCOMPATIBLE_DRIVER;
    if (pLayerName) {
        if (pCount) *pCount = 0;
        return VK_SUCCESS;
    }
    uint32_t mali_cnt = 0;
    mali_vkdev->EnumerateInstanceExtensionProperties(NULL, &mali_cnt, NULL);
    VkExtensionProperties *mali_exts = calloc(mali_cnt ? mali_cnt : 1, sizeof(*mali_exts));
    if (mali_cnt) mali_vkdev->EnumerateInstanceExtensionProperties(NULL, &mali_cnt, mali_exts);

    uint32_t total = mali_cnt;
    for (size_t i = 0; i < sizeof(extra_inst_exts) / sizeof(extra_inst_exts[0]); i++) {
        int dup = 0;
        for (uint32_t j = 0; j < mali_cnt; j++) {
            if (strcmp(mali_exts[j].extensionName, extra_inst_exts[i].extensionName) == 0) { dup = 1; break; }
        }
        if (!dup) total++;
    }
    if (!pProps) {
        *pCount = total;
        free(mali_exts);
        return VK_SUCCESS;
    }
    uint32_t written = 0;
    for (uint32_t j = 0; j < mali_cnt && written < *pCount; j++) {
        pProps[written++] = mali_exts[j];
    }
    for (size_t i = 0; i < sizeof(extra_inst_exts) / sizeof(extra_inst_exts[0]) && written < *pCount; i++) {
        int dup = 0;
        for (uint32_t j = 0; j < mali_cnt; j++) {
            if (strcmp(mali_exts[j].extensionName, extra_inst_exts[i].extensionName) == 0) { dup = 1; break; }
        }
        if (!dup) pProps[written++] = extra_inst_exts[i];
    }
    free(mali_exts);
    VkResult res = (written < total) ? 5 /* VK_INCOMPLETE */ : VK_SUCCESS;
    *pCount = written;
    return res;
}

static VkResult icd_EnumerateInstanceVersion(uint32_t *pApiVersion) {
    if (pApiVersion) *pApiVersion = (1u << 22) | (1u << 12) | 177u;
    return VK_SUCCESS;
}

static VkResult icd_CreateInstance(const VkInstanceCreateInfo *pCreateInfo, const void *pAllocator, VkInstance *pInstance) {
    if (!init_mali_hal()) return VK_ERROR_INCOMPATIBLE_DRIVER;
    VkInstanceCreateInfo ci = *pCreateInfo;
    const char **filtered = NULL;
    uint32_t fcnt = 0;
    if (ci.enabledExtensionCount > 0 && ci.ppEnabledExtensionNames) {
        filtered = (const char **)calloc(ci.enabledExtensionCount, sizeof(const char *));
        for (uint32_t i = 0; i < ci.enabledExtensionCount; i++) {
            if (!is_our_inst_ext(ci.ppEnabledExtensionNames[i])) {
                filtered[fcnt++] = ci.ppEnabledExtensionNames[i];
            }
        }
        ci.enabledExtensionCount = fcnt;
        ci.ppEnabledExtensionNames = filtered;
    }
    VkResult r = mali_vkdev->CreateInstance(&ci, pAllocator, pInstance);
    free(filtered);
    if (r == VK_SUCCESS && pInstance && *pInstance) {
        InstEntry *ie = (InstEntry *)calloc(1, sizeof(*ie));
        ie->inst = *pInstance;
        ie->pEnumPhys = (void *)mali_vkdev->GetInstanceProcAddr(*pInstance, "vkEnumeratePhysicalDevices");
        ie->pGetMemProps = (void *)mali_vkdev->GetInstanceProcAddr(*pInstance, "vkGetPhysicalDeviceMemoryProperties");
        ie->pEnumDevExts = (void *)mali_vkdev->GetInstanceProcAddr(*pInstance, "vkEnumerateDeviceExtensionProperties");
        ie->pCreateDevice = (void *)mali_vkdev->GetInstanceProcAddr(*pInstance, "vkCreateDevice");
        ie->pGDPA = (void *)mali_vkdev->GetInstanceProcAddr(*pInstance, "vkGetDeviceProcAddr");
        ie->pDestroyInst = (void *)mali_vkdev->GetInstanceProcAddr(*pInstance, "vkDestroyInstance");
        if (ie->pEnumPhys) {
            uint32_t n = 4;
            ie->pEnumPhys(*pInstance, &n, ie->phys_devs);
            ie->phys_count = n;
        }
        pthread_mutex_lock(&state_mu);
        ie->next = inst_list;
        inst_list = ie;
        pthread_mutex_unlock(&state_mu);
    }
    return r;
}

static void icd_DestroyInstance(VkInstance inst, const void *pAllocator) {
    void (*pDestroy)(VkInstance, const void *) = NULL;
    pthread_mutex_lock(&state_mu);
    InstEntry **pp = &inst_list;
    while (*pp) {
        if ((*pp)->inst == inst) {
            InstEntry *ie = *pp;
            *pp = ie->next;
            pDestroy = ie->pDestroyInst;
            free(ie);
            break;
        }
        pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&state_mu);
    if (pDestroy) pDestroy(inst, pAllocator);
}

static VkResult icd_EnumerateDeviceExtensionProperties(VkPhysicalDevice phys, const char *pLayerName, uint32_t *pCount, VkExtensionProperties *pProps) {
    if (pLayerName) {
        if (pCount) *pCount = 0;
        return VK_SUCCESS;
    }
    pthread_mutex_lock(&state_mu);
    InstEntry *ie = find_inst_by_phys_locked(phys);
    VkResult (*fn)(VkPhysicalDevice, const char *, uint32_t *, VkExtensionProperties *) = ie ? ie->pEnumDevExts : NULL;
    pthread_mutex_unlock(&state_mu);
    if (!fn) return VK_ERROR_INITIALIZATION_FAILED;

    uint32_t mali_cnt = 0;
    fn(phys, NULL, &mali_cnt, NULL);
    VkExtensionProperties *mali_exts = calloc(mali_cnt ? mali_cnt : 1, sizeof(*mali_exts));
    if (mali_cnt) fn(phys, NULL, &mali_cnt, mali_exts);

    uint32_t total = mali_cnt;
    for (size_t i = 0; i < sizeof(extra_dev_exts) / sizeof(extra_dev_exts[0]); i++) {
        int dup = 0;
        for (uint32_t j = 0; j < mali_cnt; j++) {
            if (strcmp(mali_exts[j].extensionName, extra_dev_exts[i].extensionName) == 0) { dup = 1; break; }
        }
        if (!dup) total++;
    }
    if (!pProps) {
        *pCount = total;
        free(mali_exts);
        return VK_SUCCESS;
    }
    uint32_t written = 0;
    for (uint32_t j = 0; j < mali_cnt && written < *pCount; j++) pProps[written++] = mali_exts[j];
    for (size_t i = 0; i < sizeof(extra_dev_exts) / sizeof(extra_dev_exts[0]) && written < *pCount; i++) {
        int dup = 0;
        for (uint32_t j = 0; j < mali_cnt; j++) {
            if (strcmp(mali_exts[j].extensionName, extra_dev_exts[i].extensionName) == 0) { dup = 1; break; }
        }
        if (!dup) pProps[written++] = extra_dev_exts[i];
    }
    free(mali_exts);
    VkResult res = (written < total) ? 5 : VK_SUCCESS;
    *pCount = written;
    return res;
}

static VkResult icd_CreateDevice(VkPhysicalDevice phys, const VkDeviceCreateInfo *pCreateInfo, const void *pAllocator, VkDevice *pDevice) {
    pthread_mutex_lock(&state_mu);
    InstEntry *ie = find_inst_by_phys_locked(phys);
    VkResult (*fn)(VkPhysicalDevice, const VkDeviceCreateInfo *, const void *, VkDevice *) = ie ? ie->pCreateDevice : NULL;
    PFN_vkVoidFunction (*gdpa)(VkDevice, const char *) = ie ? ie->pGDPA : NULL;
    void (*get_mem)(VkPhysicalDevice, VkPhysicalDeviceMemoryProperties *) = ie ? ie->pGetMemProps : NULL;
    VkInstance inst = ie ? ie->inst : NULL;
    pthread_mutex_unlock(&state_mu);
    if (!fn) return VK_ERROR_INITIALIZATION_FAILED;

    VkDeviceCreateInfo ci = *pCreateInfo;
    const char **filtered = NULL;
    uint32_t fcnt = 0;
    if (ci.enabledExtensionCount > 0 && ci.ppEnabledExtensionNames) {
        filtered = (const char **)calloc(ci.enabledExtensionCount, sizeof(const char *));
        for (uint32_t i = 0; i < ci.enabledExtensionCount; i++) {
            if (!is_our_dev_ext(ci.ppEnabledExtensionNames[i])) {
                filtered[fcnt++] = ci.ppEnabledExtensionNames[i];
            }
        }
        ci.enabledExtensionCount = fcnt;
        ci.ppEnabledExtensionNames = filtered;
    }
    VkResult r = fn(phys, &ci, pAllocator, pDevice);
    free(filtered);

    if (r == VK_SUCCESS && pDevice && *pDevice && gdpa) {
        DevEntry *de = (DevEntry *)calloc(1, sizeof(*de));
        de->dev = *pDevice;
        de->phys = phys;
        de->inst = inst;
        de->qfam = (ci.queueCreateInfoCount > 0 && ci.pQueueCreateInfos) ? ci.pQueueCreateInfos[0].queueFamilyIndex : 0;
        if (get_mem) get_mem(phys, &de->mem_props);
        de->pGDPA = gdpa;
        de->pDestroyDevice = (void *)gdpa(*pDevice, "vkDestroyDevice");
        de->pGetDeviceQueue = (void *)gdpa(*pDevice, "vkGetDeviceQueue");
        de->pDeviceWaitIdle = (void *)gdpa(*pDevice, "vkDeviceWaitIdle");
        de->pCreateImage = (void *)gdpa(*pDevice, "vkCreateImage");
        de->pDestroyImage = (void *)gdpa(*pDevice, "vkDestroyImage");
        de->pGetImageMemReqs = (void *)gdpa(*pDevice, "vkGetImageMemoryRequirements");
        de->pBindImageMem = (void *)gdpa(*pDevice, "vkBindImageMemory");
        de->pCreateBuffer = (void *)gdpa(*pDevice, "vkCreateBuffer");
        de->pDestroyBuffer = (void *)gdpa(*pDevice, "vkDestroyBuffer");
        de->pGetBufferMemReqs = (void *)gdpa(*pDevice, "vkGetBufferMemoryRequirements");
        de->pBindBufferMem = (void *)gdpa(*pDevice, "vkBindBufferMemory");
        de->pAllocMem = (void *)gdpa(*pDevice, "vkAllocateMemory");
        de->pFreeMem = (void *)gdpa(*pDevice, "vkFreeMemory");
        de->pMapMem = (void *)gdpa(*pDevice, "vkMapMemory");
        de->pUnmapMem = (void *)gdpa(*pDevice, "vkUnmapMemory");
        de->pInvalidateMem = (void *)gdpa(*pDevice, "vkInvalidateMappedMemoryRanges");
        de->pCreateCmdPool = (void *)gdpa(*pDevice, "vkCreateCommandPool");
        de->pDestroyCmdPool = (void *)gdpa(*pDevice, "vkDestroyCommandPool");
        de->pAllocCmdBufs = (void *)gdpa(*pDevice, "vkAllocateCommandBuffers");
        de->pBeginCmdBuf = (void *)gdpa(*pDevice, "vkBeginCommandBuffer");
        de->pEndCmdBuf = (void *)gdpa(*pDevice, "vkEndCommandBuffer");
        de->pCmdBarrier = (void *)gdpa(*pDevice, "vkCmdPipelineBarrier");
        de->pCmdCopyImgToBuf = (void *)gdpa(*pDevice, "vkCmdCopyImageToBuffer");
        de->pCreateFence = (void *)gdpa(*pDevice, "vkCreateFence");
        de->pDestroyFence = (void *)gdpa(*pDevice, "vkDestroyFence");
        de->pResetFences = (void *)gdpa(*pDevice, "vkResetFences");
        de->pWaitForFences = (void *)gdpa(*pDevice, "vkWaitForFences");
        de->pQueueSubmit = (void *)gdpa(*pDevice, "vkQueueSubmit");
        if (de->pGetDeviceQueue) {
            de->pGetDeviceQueue(*pDevice, de->qfam, 0, &de->default_queue);
        }
        pthread_mutex_lock(&state_mu);
        de->next = dev_list;
        dev_list = de;
        pthread_mutex_unlock(&state_mu);
    }
    return r;
}

static void icd_DestroyDevice(VkDevice dev, const void *pAllocator) {
    void (*pDestroy)(VkDevice, const void *) = NULL;
    pthread_mutex_lock(&state_mu);
    DevEntry **pp = &dev_list;
    while (*pp) {
        if ((*pp)->dev == dev) {
            DevEntry *de = *pp;
            *pp = de->next;
            pDestroy = de->pDestroyDevice;
            free(de);
            break;
        }
        pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&state_mu);
    if (pDestroy) pDestroy(dev, pAllocator);
}

/* ---- WSI Surface functions ---- */
static VkResult icd_CreateXlibSurfaceKHR(VkInstance inst, const VkXlibSurfaceCreateInfoKHR *pCI, const void *pAlloc, VkSurfaceKHR *pSurf) {
    (void)inst; (void)pAlloc;
    VkIcdSurfaceXlib *s = (VkIcdSurfaceXlib *)calloc(1, sizeof(*s));
    if (!s) return VK_ERROR_OUT_OF_HOST_MEMORY;
    s->base.platform = VK_ICD_WSI_PLATFORM_XLIB;
    s->dpy = pCI->dpy;
    s->window = pCI->window;
    *pSurf = (VkSurfaceKHR)(uintptr_t)s;
    return VK_SUCCESS;
}

static VkResult icd_CreateXcbSurfaceKHR(VkInstance inst, const VkXcbSurfaceCreateInfoKHR *pCI, const void *pAlloc, VkSurfaceKHR *pSurf) {
    (void)inst; (void)pAlloc;
    VkIcdSurfaceXcb *s = (VkIcdSurfaceXcb *)calloc(1, sizeof(*s));
    if (!s) return VK_ERROR_OUT_OF_HOST_MEMORY;
    s->base.platform = VK_ICD_WSI_PLATFORM_XCB;
    s->connection = pCI->connection;
    s->window = pCI->window;
    *pSurf = (VkSurfaceKHR)(uintptr_t)s;
    return VK_SUCCESS;
}

static void icd_DestroySurfaceKHR(VkInstance inst, VkSurfaceKHR surf, const void *pAlloc) {
    (void)inst; (void)pAlloc;
    if (surf) free((void *)(uintptr_t)surf);
}

static VkBool32 icd_GetPhysicalDeviceXlibPresentationSupportKHR(VkPhysicalDevice phys, uint32_t qf, void *dpy, unsigned long vis) {
    (void)phys; (void)qf; (void)dpy; (void)vis;
    return VK_TRUE;
}

static VkBool32 icd_GetPhysicalDeviceXcbPresentationSupportKHR(VkPhysicalDevice phys, uint32_t qf, void *conn, uint32_t vis) {
    (void)phys; (void)qf; (void)conn; (void)vis;
    return VK_TRUE;
}

static VkResult icd_GetPhysicalDeviceSurfaceSupportKHR(VkPhysicalDevice phys, uint32_t qf, VkSurfaceKHR surf, VkBool32 *pSupported) {
    (void)phys; (void)qf; (void)surf;
    if (pSupported) *pSupported = VK_TRUE;
    return VK_SUCCESS;
}

static VkResult icd_GetPhysicalDeviceSurfaceCapabilitiesKHR(VkPhysicalDevice phys, VkSurfaceKHR surf, VkSurfaceCapabilitiesKHR *pCaps) {
    (void)phys;
    uint32_t w = 1080, h = 2400;
    query_xwin_size(surface_get_xwin(surf), &w, &h);
    memset(pCaps, 0, sizeof(*pCaps));
    pCaps->minImageCount = 2;
    pCaps->maxImageCount = MAX_SWAPCHAIN_IMAGES;
    pCaps->currentExtent.width = w;
    pCaps->currentExtent.height = h;
    pCaps->minImageExtent.width = 1;
    pCaps->minImageExtent.height = 1;
    pCaps->maxImageExtent.width = 4096;
    pCaps->maxImageExtent.height = 4096;
    pCaps->maxImageArrayLayers = 1;
    pCaps->supportedTransforms = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    pCaps->currentTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    pCaps->supportedCompositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR | VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    pCaps->supportedUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                                 VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    return VK_SUCCESS;
}

static VkResult icd_GetPhysicalDeviceSurfaceCapabilities2KHR(VkPhysicalDevice phys, const VkPhysicalDeviceSurfaceInfo2KHR *pInfo, VkSurfaceCapabilities2KHR *pCaps2) {
    return icd_GetPhysicalDeviceSurfaceCapabilitiesKHR(phys, pInfo->surface, &pCaps2->surfaceCapabilities);
}

static const VkSurfaceFormatKHR supported_formats[] = {
    { VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR },
    { VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR },
    { VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR },
    { VK_FORMAT_R8G8B8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR }
};

static VkResult icd_GetPhysicalDeviceSurfaceFormatsKHR(VkPhysicalDevice phys, VkSurfaceKHR surf, uint32_t *pCount, VkSurfaceFormatKHR *pFormats) {
    (void)phys; (void)surf;
    uint32_t total = (uint32_t)(sizeof(supported_formats) / sizeof(supported_formats[0]));
    if (!pFormats) {
        *pCount = total;
        return VK_SUCCESS;
    }
    uint32_t n = *pCount < total ? *pCount : total;
    for (uint32_t i = 0; i < n; i++) pFormats[i] = supported_formats[i];
    VkResult res = (n < total) ? 5 : VK_SUCCESS;
    *pCount = n;
    return res;
}

static VkResult icd_GetPhysicalDeviceSurfaceFormats2KHR(VkPhysicalDevice phys, const VkPhysicalDeviceSurfaceInfo2KHR *pInfo, uint32_t *pCount, VkSurfaceFormat2KHR *pFormats2) {
    (void)phys; (void)pInfo;
    uint32_t total = (uint32_t)(sizeof(supported_formats) / sizeof(supported_formats[0]));
    if (!pFormats2) {
        *pCount = total;
        return VK_SUCCESS;
    }
    uint32_t n = *pCount < total ? *pCount : total;
    for (uint32_t i = 0; i < n; i++) pFormats2[i].surfaceFormat = supported_formats[i];
    VkResult res = (n < total) ? 5 : VK_SUCCESS;
    *pCount = n;
    return res;
}

static const uint32_t supported_present_modes[] = {
    VK_PRESENT_MODE_FIFO_KHR,
    VK_PRESENT_MODE_MAILBOX_KHR,
    VK_PRESENT_MODE_IMMEDIATE_KHR,
    VK_PRESENT_MODE_FIFO_RELAXED_KHR
};

static VkResult icd_GetPhysicalDeviceSurfacePresentModesKHR(VkPhysicalDevice phys, VkSurfaceKHR surf, uint32_t *pCount, uint32_t *pModes) {
    (void)phys; (void)surf;
    uint32_t total = (uint32_t)(sizeof(supported_present_modes) / sizeof(supported_present_modes[0]));
    if (!pModes) {
        *pCount = total;
        return VK_SUCCESS;
    }
    uint32_t n = *pCount < total ? *pCount : total;
    for (uint32_t i = 0; i < n; i++) pModes[i] = supported_present_modes[i];
    VkResult res = (n < total) ? 5 : VK_SUCCESS;
    *pCount = n;
    return res;
}

/* ---- WSI Swapchain functions ---- */
static VkResult icd_CreateSwapchainKHR(VkDevice dev, const VkSwapchainCreateInfoKHR *pCI, const void *pAlloc, VkSwapchainKHR *pSwapchain) {
    (void)pAlloc;
    pthread_mutex_lock(&state_mu);
    DevEntry *de = find_dev_locked(dev);
    pthread_mutex_unlock(&state_mu);
    if (!de) return VK_ERROR_INITIALIZATION_FAILED;

    Swapchain *sc = (Swapchain *)calloc(1, sizeof(*sc));
    if (!sc) return VK_ERROR_OUT_OF_HOST_MEMORY;
    sc->de = de;
    sc->xwin = surface_get_xwin(pCI->surface);
    sc->width = pCI->imageExtent.width;
    sc->height = pCI->imageExtent.height;
    sc->format = pCI->imageFormat;
    sc->need_swizzle = (pCI->imageFormat == VK_FORMAT_R8G8B8A8_UNORM || pCI->imageFormat == VK_FORMAT_R8G8B8A8_SRGB) ? 1 : 0;
    sc->img_count = pCI->minImageCount;
    if (sc->img_count < 2) sc->img_count = 2;
    if (sc->img_count > MAX_SWAPCHAIN_IMAGES) sc->img_count = MAX_SWAPCHAIN_IMAGES;
    sc->present_queue = de->default_queue;
    sc->staging_size = (VkDeviceSize)sc->width * (VkDeviceSize)sc->height * 4ULL;
    pthread_mutex_init(&sc->mu, NULL);
    pthread_cond_init(&sc->cv, NULL);

    VkCommandPoolCreateInfo cpci = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, NULL, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, de->qfam };
    if (de->pCreateCmdPool(dev, &cpci, NULL, &sc->cmd_pool) != VK_SUCCESS) {
        free(sc);
        return VK_ERROR_INITIALIZATION_FAILED;
    }

    VkCommandBufferAllocateInfo cbai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, NULL, sc->cmd_pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, sc->img_count };
    if (de->pAllocCmdBufs(dev, &cbai, sc->cmds) != VK_SUCCESS) {
        de->pDestroyCmdPool(dev, sc->cmd_pool, NULL);
        free(sc);
        return VK_ERROR_INITIALIZATION_FAILED;
    }

    for (uint32_t i = 0; i < sc->img_count; i++) {
        VkImageCreateInfo ici;
        memset(&ici, 0, sizeof(ici));
        ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ici.imageType = VK_IMAGE_TYPE_2D;
        ici.format = sc->format;
        ici.extent.width = sc->width;
        ici.extent.height = sc->height;
        ici.extent.depth = 1;
        ici.mipLevels = 1;
        ici.arrayLayers = pCI->imageArrayLayers ? pCI->imageArrayLayers : 1;
        ici.samples = VK_SAMPLE_COUNT_1_BIT;
        ici.tiling = VK_IMAGE_TILING_OPTIMAL;
        ici.usage = pCI->imageUsage | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        if (de->pCreateImage(dev, &ici, NULL, &sc->images[i]) != VK_SUCCESS) goto fail;

        VkMemoryRequirements mr;
        de->pGetImageMemReqs(dev, sc->images[i], &mr);
        uint32_t mtype = pick_mem_type(&de->mem_props, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0);
        VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, NULL, mr.size, mtype };
        if (de->pAllocMem(dev, &mai, NULL, &sc->img_mem[i]) != VK_SUCCESS) goto fail;
        if (de->pBindImageMem(dev, sc->images[i], sc->img_mem[i], 0) != VK_SUCCESS) goto fail;

        VkBufferCreateInfo bci;
        memset(&bci, 0, sizeof(bci));
        bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bci.size = sc->staging_size;
        bci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        if (de->pCreateBuffer(dev, &bci, NULL, &sc->staging_buf[i]) != VK_SUCCESS) goto fail;

        VkMemoryRequirements bmr;
        de->pGetBufferMemReqs(dev, sc->staging_buf[i], &bmr);
        uint32_t bmtype = pick_mem_type(&de->mem_props, bmr.memoryTypeBits,
                                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
                                        VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        if (de->mem_props.memoryTypes[bmtype].propertyFlags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) {
            sc->staging_cached = 1;
        }
        VkMemoryAllocateInfo bmai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, NULL, bmr.size, bmtype };
        if (de->pAllocMem(dev, &bmai, NULL, &sc->staging_mem[i]) != VK_SUCCESS) goto fail;
        if (de->pBindBufferMem(dev, sc->staging_buf[i], sc->staging_mem[i], 0) != VK_SUCCESS) goto fail;
        if (de->pMapMem(dev, sc->staging_mem[i], 0, sc->staging_size, 0, (void **)&sc->staging_ptr[i]) != VK_SUCCESS) goto fail;

        VkFenceCreateInfo fci = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, NULL, 0 };
        if (de->pCreateFence(dev, &fci, NULL, &sc->fences[i]) != VK_SUCCESS) goto fail;

        /* Pre-record hardware image -> staging buffer copy command buffer */
        VkCommandBufferBeginInfo cbbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, NULL, 0, NULL };
        de->pBeginCmdBuf(sc->cmds[i], &cbbi);

        VkImageMemoryBarrier b1;
        memset(&b1, 0, sizeof(b1));
        b1.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        b1.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
        b1.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        b1.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        b1.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        b1.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b1.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b1.image = sc->images[i];
        b1.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        b1.subresourceRange.levelCount = 1;
        b1.subresourceRange.layerCount = 1;
        de->pCmdBarrier(sc->cmds[i], VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                        0, 0, NULL, 0, NULL, 1, &b1);

        VkBufferImageCopy bic;
        memset(&bic, 0, sizeof(bic));
        bic.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        bic.imageSubresource.layerCount = 1;
        bic.imageExtent.width = sc->width;
        bic.imageExtent.height = sc->height;
        bic.imageExtent.depth = 1;
        de->pCmdCopyImgToBuf(sc->cmds[i], sc->images[i], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                             sc->staging_buf[i], 1, &bic);

        VkImageMemoryBarrier b2 = b1;
        b2.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        b2.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;
        b2.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        b2.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        de->pCmdBarrier(sc->cmds[i], VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                        0, 0, NULL, 0, NULL, 1, &b2);

        de->pEndCmdBuf(sc->cmds[i]);
    }

    if (pthread_create(&sc->th, NULL, sc_present_thread, sc) == 0) {
        sc->th_started = 1;
    }
    *pSwapchain = (VkSwapchainKHR)(uintptr_t)sc;
    return VK_SUCCESS;

fail:
    for (uint32_t i = 0; i < sc->img_count; i++) {
        if (sc->fences[i]) de->pDestroyFence(dev, sc->fences[i], NULL);
        if (sc->staging_ptr[i]) de->pUnmapMem(dev, sc->staging_mem[i]);
        if (sc->staging_buf[i]) de->pDestroyBuffer(dev, sc->staging_buf[i], NULL);
        if (sc->staging_mem[i]) de->pFreeMem(dev, sc->staging_mem[i], NULL);
        if (sc->images[i]) de->pDestroyImage(dev, sc->images[i], NULL);
        if (sc->img_mem[i]) de->pFreeMem(dev, sc->img_mem[i], NULL);
    }
    if (sc->cmd_pool) de->pDestroyCmdPool(dev, sc->cmd_pool, NULL);
    pthread_cond_destroy(&sc->cv);
    pthread_mutex_destroy(&sc->mu);
    free(sc);
    return VK_ERROR_OUT_OF_DEVICE_MEMORY;
}

static void icd_DestroySwapchainKHR(VkDevice dev, VkSwapchainKHR swapchain, const void *pAlloc) {
    (void)pAlloc;
    if (!swapchain) return;
    Swapchain *sc = (Swapchain *)(uintptr_t)swapchain;
    DevEntry *de = sc->de;
    if (sc->th_started) {
        pthread_mutex_lock(&sc->mu);
        sc->stop = 1;
        pthread_cond_broadcast(&sc->cv);
        pthread_mutex_unlock(&sc->mu);
        pthread_join(sc->th, NULL);
    }
    if (de && de->pDeviceWaitIdle) de->pDeviceWaitIdle(dev);
    for (uint32_t i = 0; i < sc->img_count; i++) {
        if (sc->fences[i]) de->pDestroyFence(dev, sc->fences[i], NULL);
        if (sc->staging_ptr[i]) de->pUnmapMem(dev, sc->staging_mem[i]);
        if (sc->staging_buf[i]) de->pDestroyBuffer(dev, sc->staging_buf[i], NULL);
        if (sc->staging_mem[i]) de->pFreeMem(dev, sc->staging_mem[i], NULL);
        if (sc->images[i]) de->pDestroyImage(dev, sc->images[i], NULL);
        if (sc->img_mem[i]) de->pFreeMem(dev, sc->img_mem[i], NULL);
    }
    if (sc->cmd_pool) de->pDestroyCmdPool(dev, sc->cmd_pool, NULL);
    pthread_cond_destroy(&sc->cv);
    pthread_mutex_destroy(&sc->mu);
    free(sc);
}

static VkResult icd_GetSwapchainImagesKHR(VkDevice dev, VkSwapchainKHR swapchain, uint32_t *pCount, VkImage *pImages) {
    (void)dev;
    Swapchain *sc = (Swapchain *)(uintptr_t)swapchain;
    if (!pImages) {
        *pCount = sc->img_count;
        return VK_SUCCESS;
    }
    uint32_t n = *pCount < sc->img_count ? *pCount : sc->img_count;
    for (uint32_t i = 0; i < n; i++) pImages[i] = sc->images[i];
    VkResult res = (n < sc->img_count) ? 5 : VK_SUCCESS;
    *pCount = n;
    return res;
}

static VkResult icd_AcquireNextImageKHR(VkDevice dev, VkSwapchainKHR swapchain, uint64_t timeout, VkSemaphore sem, VkFence fence, uint32_t *pIdx) {
    (void)dev; (void)timeout;
    Swapchain *sc = (Swapchain *)(uintptr_t)swapchain;
    uint32_t idx = sc->next_acq;
    sc->next_acq = (idx + 1) % sc->img_count;

    pthread_mutex_lock(&sc->mu);
    while (sc->slot_busy[idx]) {
        pthread_cond_wait(&sc->cv, &sc->mu);
    }
    pthread_mutex_unlock(&sc->mu);

    *pIdx = idx;
    if ((sem != VK_NULL_HANDLE || fence != VK_NULL_HANDLE) && sc->present_queue && sc->de->pQueueSubmit) {
        VkSubmitInfo si;
        memset(&si, 0, sizeof(si));
        si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        if (sem != VK_NULL_HANDLE) {
            si.signalSemaphoreCount = 1;
            si.pSignalSemaphores = &sem;
        }
        sc->de->pQueueSubmit(sc->present_queue, 1, &si, fence);
    }
    return VK_SUCCESS;
}

static VkResult icd_AcquireNextImage2KHR(VkDevice dev, const VkAcquireNextImageInfoKHR *pInfo, uint32_t *pIdx) {
    return icd_AcquireNextImageKHR(dev, pInfo->swapchain, pInfo->timeout, pInfo->semaphore, pInfo->fence, pIdx);
}

static VkResult icd_QueuePresentKHR(VkQueue queue, const VkPresentInfoKHR *pPI) {
    VkResult overall = VK_SUCCESS;
    for (uint32_t k = 0; k < pPI->swapchainCount; k++) {
        Swapchain *sc = (Swapchain *)(uintptr_t)pPI->pSwapchains[k];
        uint32_t idx = pPI->pImageIndices[k];
        DevEntry *de = sc->de;
        sc->present_queue = queue;

        de->pResetFences(de->dev, 1, &sc->fences[idx]);

        VkFlags wait_stages[8];
        uint32_t wcnt = (k == 0) ? pPI->waitSemaphoreCount : 0;
        if (wcnt > 8) wcnt = 8;
        for (uint32_t w = 0; w < wcnt; w++) wait_stages[w] = VK_PIPELINE_STAGE_TRANSFER_BIT;

        VkSubmitInfo si;
        memset(&si, 0, sizeof(si));
        si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        si.waitSemaphoreCount = wcnt;
        si.pWaitSemaphores = wcnt ? pPI->pWaitSemaphores : NULL;
        si.pWaitDstStageMask = wcnt ? wait_stages : NULL;
        si.commandBufferCount = 1;
        si.pCommandBuffers = &sc->cmds[idx];

        VkResult r = de->pQueueSubmit(queue, 1, &si, sc->fences[idx]);
        if (r == VK_SUCCESS) {
            pthread_mutex_lock(&sc->mu);
            sc->slot_busy[idx] = 1;
            sc->ring[sc->ring_tail] = idx;
            sc->ring_tail = (sc->ring_tail + 1) % (MAX_SWAPCHAIN_IMAGES + 1);
            pthread_cond_broadcast(&sc->cv);
            pthread_mutex_unlock(&sc->mu);
        } else {
            overall = r;
        }
        if (pPI->pResults) pPI->pResults[k] = r;
    }
    return overall;
}

static VkResult icd_GetDeviceGroupPresentCapabilitiesKHR(VkDevice dev, VkDeviceGroupPresentCapabilitiesKHR *pCaps) {
    (void)dev;
    memset(pCaps->presentMask, 0, sizeof(pCaps->presentMask));
    pCaps->presentMask[0] = 1;
    pCaps->modes = 1; /* VK_DEVICE_GROUP_PRESENT_MODE_LOCAL_BIT_KHR */
    return VK_SUCCESS;
}

static VkResult icd_GetDeviceGroupSurfacePresentModesKHR(VkDevice dev, VkSurfaceKHR surf, VkFlags *pModes) {
    (void)dev; (void)surf;
    if (pModes) *pModes = 1;
    return VK_SUCCESS;
}

static VkResult icd_GetPhysicalDevicePresentRectanglesKHR(VkPhysicalDevice phys, VkSurfaceKHR surf, uint32_t *pCount, VkRect2D *pRects) {
    (void)phys;
    if (!pRects) { *pCount = 1; return VK_SUCCESS; }
    if (*pCount >= 1) {
        uint32_t w = 1080, h = 2400;
        query_xwin_size(surface_get_xwin(surf), &w, &h);
        pRects[0].offset.x = 0; pRects[0].offset.y = 0;
        pRects[0].extent.width = w; pRects[0].extent.height = h;
        *pCount = 1;
    }
    return VK_SUCCESS;
}

/* ---- Dispatch lookup helpers ---- */
static PFN_vkVoidFunction lookup_dev_override(const char *pName) {
    if (!pName) return NULL;
    if (strcmp(pName, "vkDestroyDevice") == 0) return (PFN_vkVoidFunction)icd_DestroyDevice;
    if (strcmp(pName, "vkCreateSwapchainKHR") == 0) return (PFN_vkVoidFunction)icd_CreateSwapchainKHR;
    if (strcmp(pName, "vkDestroySwapchainKHR") == 0) return (PFN_vkVoidFunction)icd_DestroySwapchainKHR;
    if (strcmp(pName, "vkGetSwapchainImagesKHR") == 0) return (PFN_vkVoidFunction)icd_GetSwapchainImagesKHR;
    if (strcmp(pName, "vkAcquireNextImageKHR") == 0) return (PFN_vkVoidFunction)icd_AcquireNextImageKHR;
    if (strcmp(pName, "vkAcquireNextImage2KHR") == 0) return (PFN_vkVoidFunction)icd_AcquireNextImage2KHR;
    if (strcmp(pName, "vkQueuePresentKHR") == 0) return (PFN_vkVoidFunction)icd_QueuePresentKHR;
    if (strcmp(pName, "vkGetDeviceGroupPresentCapabilitiesKHR") == 0) return (PFN_vkVoidFunction)icd_GetDeviceGroupPresentCapabilitiesKHR;
    if (strcmp(pName, "vkGetDeviceGroupSurfacePresentModesKHR") == 0) return (PFN_vkVoidFunction)icd_GetDeviceGroupSurfacePresentModesKHR;
    return NULL;
}

static PFN_vkVoidFunction icd_GetDeviceProcAddr(VkDevice dev, const char *pName) {
    if (!pName) return NULL;
    if (strcmp(pName, "vkGetDeviceProcAddr") == 0) return (PFN_vkVoidFunction)icd_GetDeviceProcAddr;
    PFN_vkVoidFunction ov = lookup_dev_override(pName);
    if (ov) return ov;
    pthread_mutex_lock(&state_mu);
    DevEntry *de = find_dev_locked(dev);
    PFN_vkVoidFunction (*gdpa)(VkDevice, const char *) = de ? de->pGDPA : NULL;
    pthread_mutex_unlock(&state_mu);
    return gdpa ? gdpa(dev, pName) : NULL;
}

static PFN_vkVoidFunction lookup_phys_override(const char *pName) {
    if (!pName) return NULL;
    if (strcmp(pName, "vkEnumerateDeviceExtensionProperties") == 0) return (PFN_vkVoidFunction)icd_EnumerateDeviceExtensionProperties;
    if (strcmp(pName, "vkCreateDevice") == 0) return (PFN_vkVoidFunction)icd_CreateDevice;
    if (strcmp(pName, "vkGetPhysicalDeviceSurfaceSupportKHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDeviceSurfaceSupportKHR;
    if (strcmp(pName, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDeviceSurfaceCapabilitiesKHR;
    if (strcmp(pName, "vkGetPhysicalDeviceSurfaceCapabilities2KHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDeviceSurfaceCapabilities2KHR;
    if (strcmp(pName, "vkGetPhysicalDeviceSurfaceFormatsKHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDeviceSurfaceFormatsKHR;
    if (strcmp(pName, "vkGetPhysicalDeviceSurfaceFormats2KHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDeviceSurfaceFormats2KHR;
    if (strcmp(pName, "vkGetPhysicalDeviceSurfacePresentModesKHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDeviceSurfacePresentModesKHR;
    if (strcmp(pName, "vkGetPhysicalDeviceXlibPresentationSupportKHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDeviceXlibPresentationSupportKHR;
    if (strcmp(pName, "vkGetPhysicalDeviceXcbPresentationSupportKHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDeviceXcbPresentationSupportKHR;
    if (strcmp(pName, "vkGetPhysicalDevicePresentRectanglesKHR") == 0) return (PFN_vkVoidFunction)icd_GetPhysicalDevicePresentRectanglesKHR;
    return NULL;
}

/* ---- Exported Khronos ICD Entrypoints ---- */
__attribute__((visibility("default")))
VkResult vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t *pSupportedVersion) {
    if (pSupportedVersion && *pSupportedVersion > 5) *pSupportedVersion = 5;
    return VK_SUCCESS;
}

__attribute__((visibility("default")))
PFN_vkVoidFunction vk_icdGetInstanceProcAddr(VkInstance instance, const char *pName) {
    if (!pName) return NULL;
    if (strcmp(pName, "vkGetInstanceProcAddr") == 0) return (PFN_vkVoidFunction)vk_icdGetInstanceProcAddr;
    if (strcmp(pName, "vkEnumerateInstanceExtensionProperties") == 0) return (PFN_vkVoidFunction)icd_EnumerateInstanceExtensionProperties;
    if (strcmp(pName, "vkEnumerateInstanceVersion") == 0) return (PFN_vkVoidFunction)icd_EnumerateInstanceVersion;
    if (strcmp(pName, "vkCreateInstance") == 0) return (PFN_vkVoidFunction)icd_CreateInstance;
    if (!instance) return NULL;

    if (strcmp(pName, "vkDestroyInstance") == 0) return (PFN_vkVoidFunction)icd_DestroyInstance;
    if (strcmp(pName, "vkGetDeviceProcAddr") == 0) return (PFN_vkVoidFunction)icd_GetDeviceProcAddr;
    if (strcmp(pName, "vkCreateXlibSurfaceKHR") == 0) return (PFN_vkVoidFunction)icd_CreateXlibSurfaceKHR;
    if (strcmp(pName, "vkCreateXcbSurfaceKHR") == 0) return (PFN_vkVoidFunction)icd_CreateXcbSurfaceKHR;
    if (strcmp(pName, "vkDestroySurfaceKHR") == 0) return (PFN_vkVoidFunction)icd_DestroySurfaceKHR;

    PFN_vkVoidFunction ov = lookup_phys_override(pName);
    if (ov) return ov;
    ov = lookup_dev_override(pName);
    if (ov) return ov;

    if (!init_mali_hal()) return NULL;
    return mali_vkdev->GetInstanceProcAddr(instance, pName);
}

__attribute__((visibility("default")))
PFN_vkVoidFunction vk_icdGetPhysicalDeviceProcAddr(VkInstance instance, const char *pName) {
    if (!instance || !pName) return NULL;
    PFN_vkVoidFunction ov = lookup_phys_override(pName);
    if (ov) return ov;
    if (strncmp(pName, "vkGetPhysicalDevice", 19) == 0 || strncmp(pName, "vkEnumerateDevice", 17) == 0) {
        if (!init_mali_hal()) return NULL;
        return mali_vkdev->GetInstanceProcAddr(instance, pName);
    }
    return NULL;
}
