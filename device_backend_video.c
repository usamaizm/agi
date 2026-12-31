#include "device_backend_video.h"

#include <errno.h>
#include <string.h>

#if defined(__linux__)
#include <fcntl.h>
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static DeviceBackendVideo default_backend = {0};

static void copy_bounded(char* dst, size_t dst_size, const char* src) {
    size_t i = 0;
    if (!dst || dst_size == 0) return;
    if (!src) src = "";
    while (src[i] && i + 1 < dst_size) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void set_reason(DeviceProbeResult* result_out, const char* reason) {
    copy_bounded(result_out->reason, sizeof(result_out->reason), reason);
}

static void clear_measured(DeviceBackendVideo* backend) {
    backend->driver[0] = '\0';
    backend->card[0] = '\0';
    backend->bus_info[0] = '\0';
    backend->raw_capabilities = 0;
}

static int path_is_valid(const char* path) {
    size_t len;
    size_t i;
    if (!path) return 0;
    len = strlen(path);
    if (len < 2 || len >= DEVICE_BACKEND_VIDEO_PATH_MAX) return 0;
    if (path[0] != '/') return 0;
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)path[i];
        if (c < 0x20 || c == 0x7f) return 0;
    }
    return 1;
}

agi_status device_backend_video_init(DeviceBackendVideo* backend,
                                     const char* path) {
    if (!backend) return AGI_ERR_INVALID;
    if (!path) path = DEVICE_BACKEND_VIDEO_DEFAULT_PATH;
    if (!path_is_valid(path)) return AGI_ERR_INVALID;
    memset(backend, 0, sizeof(*backend));
    copy_bounded(backend->path, sizeof(backend->path), path);
    backend->initialized = 1;
    return AGI_OK;
}

void device_backend_video_classify(uint32_t capabilities,
                                   uint32_t device_caps,
                                   DeviceProbeResult* result_out) {
    uint32_t effective;
    if (!result_out) return;
    memset(result_out, 0, sizeof(*result_out));
    effective = (capabilities & DEVICE_BACKEND_VIDEO_CAP_DEVICE_CAPS)
                    ? device_caps
                    : capabilities;
    if ((effective & DEVICE_BACKEND_VIDEO_CAP_VIDEO_CAPTURE) == 0) {
        result_out->status = DEVICE_STATUS_UNAVAILABLE;
        set_reason(result_out, "device does not report video capture");
        return;
    }
    result_out->status = DEVICE_STATUS_AVAILABLE;
    result_out->capabilities = DEVICE_CAP_READ;
    if (effective & DEVICE_BACKEND_VIDEO_CAP_STREAMING)
        result_out->capabilities |= DEVICE_CAP_STREAM;
}

void device_backend_video_errno_result(int error_number,
                                       DeviceProbeResult* result_out) {
    if (!result_out) return;
    memset(result_out, 0, sizeof(*result_out));
    switch (error_number) {
        case ENOENT:
        case ENODEV:
        case ENXIO:
            result_out->status = DEVICE_STATUS_UNAVAILABLE;
            set_reason(result_out, "no video capture device at path");
            break;
        case ENOTTY:
        case EINVAL:
            result_out->status = DEVICE_STATUS_UNAVAILABLE;
            set_reason(result_out, "not a V4L2 video capture device");
            break;
        case EACCES:
        case EPERM:
            result_out->status = DEVICE_STATUS_UNKNOWN;
            set_reason(result_out, "permission denied opening device");
            break;
        case EBUSY:
            result_out->status = DEVICE_STATUS_UNKNOWN;
            set_reason(result_out, "video device busy");
            break;
        default:
            result_out->status = DEVICE_STATUS_UNKNOWN;
            set_reason(result_out, "video device probe failed");
            break;
    }
}

static void record_outcome(DeviceBackendVideo* backend,
                           const DeviceProbeResult* result) {
    backend->probe_count++;
    if (result->status == DEVICE_STATUS_AVAILABLE)
        backend->available_count++;
    else if (result->status == DEVICE_STATUS_UNAVAILABLE)
        backend->unavailable_count++;
    else
        backend->unknown_count++;
    if (result->status != DEVICE_STATUS_AVAILABLE)
        clear_measured(backend);
}

#if defined(__linux__)
/* Kernel identity strings are fixed-size and may lack a NUL;
 * copy bounded and keep only printable characters. */
static void copy_kernel_info(char* dst, size_t dst_size,
                             const unsigned char* src, size_t src_size) {
    size_t i = 0;
    while (i < src_size && src[i] && i + 1 < dst_size) {
        unsigned char c = src[i];
        dst[i] = (c >= 0x20 && c < 0x7f) ? (char)c : '?';
        i++;
    }
    dst[i] = '\0';
}

static agi_status probe_linux(DeviceBackendVideo* backend,
                              DeviceProbeResult* result_out) {
    struct v4l2_capability cap;
    struct stat st;
    int fd;
    int rc;

    fd = open(backend->path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        device_backend_video_errno_result(errno, result_out);
        return AGI_OK;
    }
    if (fstat(fd, &st) != 0) {
        device_backend_video_errno_result(errno, result_out);
        (void)close(fd);
        return AGI_OK;
    }
    if (!S_ISCHR(st.st_mode)) {
        memset(result_out, 0, sizeof(*result_out));
        result_out->status = DEVICE_STATUS_UNAVAILABLE;
        set_reason(result_out, "not a character device");
        (void)close(fd);
        return AGI_OK;
    }
    memset(&cap, 0, sizeof(cap));
    do {
        rc = ioctl(fd, VIDIOC_QUERYCAP, &cap);
    } while (rc != 0 && errno == EINTR);
    if (rc != 0) {
        device_backend_video_errno_result(errno, result_out);
        (void)close(fd);
        return AGI_OK;
    }
    (void)close(fd);
    device_backend_video_classify(cap.capabilities, cap.device_caps,
                                  result_out);
    if (result_out->status == DEVICE_STATUS_AVAILABLE) {
        backend->raw_capabilities =
            (cap.capabilities & V4L2_CAP_DEVICE_CAPS) ? cap.device_caps
                                                       : cap.capabilities;
        copy_kernel_info(backend->driver, sizeof(backend->driver),
                         cap.driver, sizeof(cap.driver));
        copy_kernel_info(backend->card, sizeof(backend->card), cap.card,
                         sizeof(cap.card));
        copy_kernel_info(backend->bus_info, sizeof(backend->bus_info),
                         cap.bus_info, sizeof(cap.bus_info));
    }
    return AGI_OK;
}
#endif

agi_status device_backend_video_probe(void* ctx,
                                      DeviceProbeResult* result_out) {
    DeviceBackendVideo* backend = (DeviceBackendVideo*)ctx;
    agi_status st;
    if (!backend || !result_out) return AGI_ERR_INVALID;
    if (!backend->initialized) return AGI_ERR_STATE;
#if defined(__linux__)
    st = probe_linux(backend, result_out);
#else
    memset(result_out, 0, sizeof(*result_out));
    result_out->status = DEVICE_STATUS_UNAVAILABLE;
    set_reason(result_out, "video capture backend unsupported here");
    st = AGI_OK;
#endif
    if (st == AGI_OK) record_outcome(backend, result_out);
    return st;
}

agi_status device_backend_video_register(DeviceBackendVideo* backend,
                                         const char* name) {
    if (!backend || !backend->initialized || !name)
        return AGI_ERR_INVALID;
    return device_probe_register(name, DEVICE_KIND_CAMERA,
                                 DEVICE_CAP_READ | DEVICE_CAP_STREAM,
                                 device_backend_video_probe, backend);
}

agi_status device_backend_video_register_default(void) {
    DeviceProbeEntry existing;
    agi_status st;
    if (device_probe_lookup(DEVICE_BACKEND_VIDEO_DEFAULT_NAME,
                            &existing) == AGI_OK)
        return AGI_ERR_STATE;
    st = device_backend_video_init(&default_backend, NULL);
    if (st != AGI_OK) return st;
    return device_backend_video_register(
        &default_backend, DEVICE_BACKEND_VIDEO_DEFAULT_NAME);
}

DeviceBackendVideo* device_backend_video_default(void) {
    return &default_backend;
}
