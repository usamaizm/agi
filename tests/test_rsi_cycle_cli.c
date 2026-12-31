#include "rsi_cycle_cli.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    assert(rsi_cycle_cli_run(NULL)==-1);
    RsiCycleCliReport rep;
    int rc=rsi_cycle_cli_run(&rep);
    if(!os_sandbox_available()){
        assert(rc==0 && !rep.ran && !rep.kept);
        printf("test_rsi_cycle_cli: unavailable fail-closed OK\n");
        return 0;
    }
    assert(rep.ran);
    assert(rc==1 && rep.kept);
    assert(rep.result.applied && !rep.result.rolled_back);
    assert(rep.slot_before==10 && rep.slot_after==11);
    assert(rep.result.proposal_id>0);
    printf("test_rsi_cycle_cli: OK\n");
    return 0;
}
