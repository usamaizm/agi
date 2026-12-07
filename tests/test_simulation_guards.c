#include "run.h"
#include "task.h"
#include "make.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    RunState run = {0};
    run_init(&run);
    assert(run.task_count == 3);
    int task_id = run_schedule(&run, "verify-output", 1, 10);
    assert(task_id >= 0);
    run_run(&run);
    assert(run.tasks[task_id].status == 0);
    assert(run_execute(&run, task_id) == -1);
    assert(run.tasks[task_id].status == 0);
    assert(run.tasks[task_id].start_time == 0);
    assert(run.tasks[task_id].duration == 0);

    TaskState task = {0};
    task_init(&task);
    task_define(&task, 7, "compile", "compile a real target", 1.0f);
    task_run(&task);
    assert(task_descriptor(&task)->status == TASK_PENDING);

    MakeState make = {0};
    make_init(&make);
    assert(make_add_target(&make, "agi", "cc ...", "") == 0);
    make_run(&make);
    assert(make.targets[0].is_built == 0);
    assert(make_build(&make, "agi") == -1);
    assert(make.targets[0].is_built == 0);
    assert(make.targets[0].last_build == 0);

    puts("test_simulation_guards: OK");
    return 0;
}
