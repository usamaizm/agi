#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../device_backend_video.h"

int main(void) {
    DeviceBackendVideo backend;
    DeviceProbeResult result;
    DeviceProbeEntry entry;

    /* Classification: capture bit decides, streaming narrows. */
    device_backend_video_classify(
        DEVICE_BACKEND_VIDEO_CAP_VIDEO_CAPTURE |
            DEVICE_BACKEND_VIDEO_CAP_STREAMING,
        0, &result);
    assert(result.status == DEVICE_STATUS_AVAILABLE);
    assert(result.capabilities ==
           (DEVICE_CAP_READ | DEVICE_CAP_STREAM));
    device_backend_video_classify(DEVICE_BACKEND_VIDEO_CAP_VIDEO_CAPTURE,
                                  0, &result);
    assert(result.status == DEVICE_STATUS_AVAILABLE);
    assert(result.capabilities == DEVICE_CAP_READ);
    device_backend_video_classify(DEVICE_BACKEND_VIDEO_CAP_STREAMING, 0,
                                  &result);
    assert(result.status == DEVICE_STATUS_UNAVAILABLE);
    assert(result.capabilities == 0);
    assert(result.reason[0] != '\0');
    /* device_caps authoritative only with DEVICE_CAPS set. */
    device_backend_video_classify(
        DEVICE_BACKEND_VIDEO_CAP_DEVICE_CAPS |
            DEVICE_BACKEND_VIDEO_CAP_VIDEO_CAPTURE,
        DEVICE_BACKEND_VIDEO_CAP_STREAMING, &result);
    assert(result.status == DEVICE_STATUS_UNAVAILABLE);
    device_backend_video_classify(
        DEVICE_BACKEND_VIDEO_CAP_DEVICE_CAPS,
        DEVICE_BACKEND_VIDEO_CAP_VIDEO_CAPTURE |
            DEVICE_BACKEND_VIDEO_CAP_STREAMING,
        &result);
    assert(result.status == DEVICE_STATUS_AVAILABLE);
    assert(result.capabilities ==
           (DEVICE_CAP_READ | DEVICE_CAP_STREAM));
    device_backend_video_classify(0, 0, NULL); /* no crash */

    /* Errno mapping is fail-closed. */
    device_backend_video_errno_result(ENOENT, &result);
    assert(result.status == DEVICE_STATUS_UNAVAILABLE);
    device_backend_video_errno_result(ENOTTY, &result);
    assert(result.status == DEVICE_STATUS_UNAVAILABLE);
    device_backend_video_errno_result(EACCES, &result);
    assert(result.status == DEVICE_STATUS_UNKNOWN);
    assert(result.capabilities == 0);
    device_backend_video_errno_result(EIO, &result);
    assert(result.status == DEVICE_STATUS_UNKNOWN);
    assert(result.reason[0] != '\0');

    /* Init validation: absolute bounded paths only. */
    memset(&backend, 0, sizeof(backend));
    assert(device_backend_video_init(NULL, NULL) == AGI_ERR_INVALID);
    assert(device_backend_video_init(&backend, "relative/video0") ==
           AGI_ERR_INVALID);
    assert(backend.initialized == 0); /* untouched on failure */
    assert(device_backend_video_init(&backend, "") == AGI_ERR_INVALID);
    assert(device_backend_video_init(&backend, "/dev/video\x01") ==
           AGI_ERR_INVALID);
    assert(device_backend_video_init(&backend, NULL) == AGI_OK);
    assert(strcmp(backend.path, "/dev/video0") == 0);

    /* Uninitialized / invalid probes fail closed. */
    memset(&backend, 0, sizeof(backend));
    assert(device_backend_video_probe(&backend, &result) ==
           AGI_ERR_STATE);
    assert(device_backend_video_probe(NULL, &result) == AGI_ERR_INVALID);
    assert(device_backend_video_register(&backend, "cam") ==
           AGI_ERR_INVALID);

    /* Real probe of a missing node: UNAVAILABLE, counted, no
     * measured identity claimed. */
    assert(device_backend_video_init(
               &backend, "/dev/video_capture_absent_agi_test") == AGI_OK);
    assert(device_backend_video_probe(&backend, &result) == AGI_OK);
#if defined(__linux__)
    assert(result.status == DEVICE_STATUS_UNAVAILABLE);
#else
    assert(result.status == DEVICE_STATUS_UNAVAILABLE);
#endif
    assert(result.capabilities == 0);
    assert(result.reason[0] != '\0');
    assert(backend.probe_count == 1);
    assert(backend.unavailable_count == 1);
    assert(backend.available_count == 0);
    assert(backend.driver[0] == '\0');
    assert(backend.raw_capabilities == 0);

#if defined(__linux__)
    /* A real character device that is not V4L2 must not be
     * claimed as a camera. */
    assert(device_backend_video_init(&backend, "/dev/null") == AGI_OK);
    assert(device_backend_video_probe(&backend, &result) == AGI_OK);
    assert(result.status == DEVICE_STATUS_UNAVAILABLE);
    assert(result.capabilities == 0);
    assert(backend.available_count == 0);
#endif

    /* Integration: default backend registered by device_probe
     * init, UNKNOWN until scanned, then measured honestly. */
    device_probe_init(device_probe_module_state());
    assert(device_probe_lookup(DEVICE_BACKEND_VIDEO_DEFAULT_NAME,
                               &entry) == AGI_OK);
    assert(entry.kind == DEVICE_KIND_CAMERA);
    assert(entry.status == DEVICE_STATUS_UNKNOWN);
    assert(device_probe_available(DEVICE_BACKEND_VIDEO_DEFAULT_NAME,
                                  DEVICE_CAP_READ) == 0);
    assert(device_backend_video_register_default() == AGI_ERR_STATE);
    assert(device_probe_scan(1000) >= 0);
    assert(device_probe_lookup(DEVICE_BACKEND_VIDEO_DEFAULT_NAME,
                               &entry) == AGI_OK);
    if (entry.status == DEVICE_STATUS_AVAILABLE) {
        /* A real camera answered QUERYCAP with capture caps. */
        assert((entry.capabilities & DEVICE_CAP_READ) != 0);
        assert((entry.capabilities &
                ~(DEVICE_CAP_READ | DEVICE_CAP_STREAM)) == 0);
        assert(device_backend_video_default()->raw_capabilities &
               DEVICE_BACKEND_VIDEO_CAP_VIDEO_CAPTURE);
    } else {
        assert(entry.capabilities == 0);
        assert(entry.reason[0] != '\0');
        assert(device_probe_available(
                   DEVICE_BACKEND_VIDEO_DEFAULT_NAME,
                   DEVICE_CAP_READ) == 0);
        assert(device_backend_video_default()->driver[0] == '\0');
    }
    assert(device_backend_video_default()->probe_count == 1);

    /* A second backend registers under its own name; duplicate
     * registration is refused. */
    assert(device_backend_video_init(
               &backend, "/dev/video_capture_absent_agi_test") == AGI_OK);
    assert(device_backend_video_register(&backend, "video_capture_9") ==
           AGI_OK);
    assert(device_backend_video_register(&backend, "video_capture_9") ==
           AGI_ERR_STATE);
    assert(device_probe_scan(2000) >= 0);
    assert(device_probe_available("video_capture_9", DEVICE_CAP_READ) ==
           0);
    assert(backend.unavailable_count == 1);

    printf("test_device_backend_video: OK\n");
    return 0;
}
