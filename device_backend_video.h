#ifndef DEVICE_BACKEND_VIDEO_H
#define DEVICE_BACKEND_VIDEO_H

/*
 * device_backend_video.h — first real device backend behind
 * device_probe: a Linux V4L2 video-capture device.
 *
 * The probe opens the device node and issues VIDIOC_QUERYCAP.
 * AVAILABLE is reported only when the kernel answers and the
 * device's own capability bits include video capture; STREAM is
 * claimed only when the device also reports streaming. A missing
 * node is UNAVAILABLE, a node that is not a V4L2 capture device
 * is UNAVAILABLE, and anything the probe cannot measure
 * (permission denied, unexpected ioctl failure, unsupported
 * platform) is UNKNOWN or UNAVAILABLE with a reason — never
 * AVAILABLE. Discovery only: this backend captures no frames and
 * claims no vision capability.
 *
 * device_probe_init() registers the default backend as
 * "video_capture_0" for /dev/video0. On a machine with no camera
 * the entry exists and scans UNAVAILABLE; that is the honest
 * answer, not a fabricated camera.
 */

#include "device_probe.h"
#include <stdint.h>

#define DEVICE_BACKEND_VIDEO_PATH_MAX 128
#define DEVICE_BACKEND_VIDEO_INFO_MAX 64
#define DEVICE_BACKEND_VIDEO_DEFAULT_PATH "/dev/video0"
#define DEVICE_BACKEND_VIDEO_DEFAULT_NAME "video_capture_0"

/* V4L2 capability bits (linux/videodev2.h values), mirrored so
 * classification is testable on platforms without V4L2. */
#define DEVICE_BACKEND_VIDEO_CAP_VIDEO_CAPTURE UINT32_C(0x00000001)
#define DEVICE_BACKEND_VIDEO_CAP_STREAMING     UINT32_C(0x04000000)
#define DEVICE_BACKEND_VIDEO_CAP_DEVICE_CAPS   UINT32_C(0x80000000)

typedef struct {
    char path[DEVICE_BACKEND_VIDEO_PATH_MAX];
    /* Measured identity from the last successful QUERYCAP;
     * cleared whenever a probe does not measure the device. */
    char driver[DEVICE_BACKEND_VIDEO_INFO_MAX];
    char card[DEVICE_BACKEND_VIDEO_INFO_MAX];
    char bus_info[DEVICE_BACKEND_VIDEO_INFO_MAX];
    uint32_t raw_capabilities; /* effective V4L2 caps; 0 unless measured */
    uint64_t probe_count;
    uint64_t available_count;
    uint64_t unavailable_count;
    uint64_t unknown_count;
    int initialized;
} DeviceBackendVideo;

/* Bind a backend to a device path (NULL selects the default
 * /dev/video0). The path must be absolute and bounded; anything
 * else is AGI_ERR_INVALID with the backend untouched. Binding
 * measures nothing: availability is decided by probing. */
agi_status device_backend_video_init(DeviceBackendVideo* backend,
                                     const char* path);

/* DeviceProbeFn: measure the bound device once. */
agi_status device_backend_video_probe(void* ctx,
                                      DeviceProbeResult* result_out);

/* Register the backend with device_probe as a CAMERA declaring
 * READ|STREAM (a probe may narrow, never widen). */
agi_status device_backend_video_register(DeviceBackendVideo* backend,
                                         const char* name);

/* Register the default /dev/video0 backend as video_capture_0.
 * Called by device_probe_init(). AGI_ERR_STATE if that name is
 * already registered. */
agi_status device_backend_video_register_default(void);
DeviceBackendVideo* device_backend_video_default(void);

/* Pure classification of V4L2 capability words into a probe
 * result. device_caps is authoritative only when capabilities
 * carries DEVICE_BACKEND_VIDEO_CAP_DEVICE_CAPS. */
void device_backend_video_classify(uint32_t capabilities,
                                   uint32_t device_caps,
                                   DeviceProbeResult* result_out);

/* Pure mapping of an open/ioctl errno to a fail-closed result:
 * absent/not-a-device errnos are UNAVAILABLE, the rest UNKNOWN. */
void device_backend_video_errno_result(int error_number,
                                       DeviceProbeResult* result_out);

#endif
