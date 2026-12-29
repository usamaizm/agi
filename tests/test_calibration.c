#include "calibration.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static int feq(float a, float b, float eps) { return fabsf(a - b) <= eps; }

int main(void) {
    calibration_init(calibration_module_state());
    assert(calibration_count() == 0);
    assert(calibration_brier() == -1.0f);   /* no data: not "perfect" */

    /* validation */
    assert(calibration_record(1, 1.5f, 1, "test") == AGI_ERR_INVALID);
    assert(calibration_record(1, -0.1f, 1, "test") == AGI_ERR_INVALID);
    assert(calibration_record(1, 0.5f, 2, "test") == AGI_ERR_INVALID);
    assert(calibration_record(1, 0.5f, 1, NULL) == AGI_ERR_INVALID);
    assert(calibration_count() == 0);

    /* A persistence failure must not leave a phantom in-memory score.
     * The current directory is a valid path string but not an appendable
     * regular file on supported CI platforms. */
    assert(calibration_set_persist_path(".") == AGI_OK);
    assert(calibration_record(7, 0.8f, 1, "persistence_failure") == AGI_ERR_IO);
    assert(calibration_count() == 0);
    assert(calibration_brier() == -1.0f);
    assert(calibration_set_persist_path(NULL) == AGI_OK);

    /* perfectly calibrated stream: confidence == outcome -> Brier 0 */
    for (int i = 0; i < 10; i++) {
        assert(calibration_record(i, 1.0f, 1, "perfect") == AGI_OK);
        assert(calibration_record(100 + i, 0.0f, 0, "perfect") == AGI_OK);
    }
    assert(calibration_count() == 20);
    assert(feq(calibration_brier_for("perfect"), 0.0f, 0.0001f));

    /* overconfident stream: 0.9 confidence, always wrong -> Brier 0.81 */
    for (int i = 0; i < 10; i++) {
        assert(calibration_record(200 + i, 0.9f, 0, "overconfident") == AGI_OK);
    }
    assert(feq(calibration_brier_for("overconfident"), 0.81f, 0.001f));
    assert(calibration_count_for("overconfident") == 10);
    assert(calibration_count_for("nonexistent") == 0);
    assert(calibration_brier_for("nonexistent") == -1.0f);

    /* reliability bins (10): bin 9 holds conf 1.0 (10 correct) and
     * conf 0.9 (10 wrong) -> accuracy 0.5; bin 0 holds conf 0.0
     * (10 outcome-0) -> accuracy 0.0; bin 5 empty -> -1 */
    float bins[10];
    assert(calibration_reliability(bins, 10) == 10);
    assert(feq(bins[9], 0.5f, 0.001f));
    assert(feq(bins[0], 0.0f, 0.001f));
    assert(bins[5] == -1.0f);

    printf("test_calibration: OK\n");
    return 0;
}
