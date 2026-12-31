#include "capabilities.h"
#include "registry.h"
#include "theory_of_mind.h"
#include "world_model.h"
#include "error.h"
#include "errors.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message msg_req(const void* p, size_t n) {
    Message m; memset(&m,0,sizeof(m)); m.type=MSG_REQUEST; m.size=n; memcpy(m.data,p,n); return m;
}
int main(void) {
    capabilities_init(capabilities_module_state());
    CapabilitiesCmdMsg c; memset(&c,0,sizeof(c)); c.magic=CAPABILITIES_CMD_MAGIC;
    c.op=CAPABILITIES_CMD_REGISTER; strcpy(c.name,"vision_read"); strcpy(c.module_name,"vision");
    c.risk_level=2; c.enabled=0; Message m=msg_req(&c,sizeof(c));
    assert(capabilities_handle_message(&m)==0);
    assert(capabilities_count(capabilities_module_state())==1);
    assert(!capabilities_has(capabilities_module_state(),"vision_read"));
    c.op=CAPABILITIES_CMD_QUERY; m=msg_req(&c,sizeof(c));
        assert(capabilities_handle_message(&m)==-1);
    c.op=CAPABILITIES_CMD_SET_ENABLED; c.enabled=1; m=msg_req(&c,sizeof(c));
    assert(capabilities_handle_message(&m)==0);
    c.op=CAPABILITIES_CMD_QUERY; m=msg_req(&c,sizeof(c));
        assert(capabilities_handle_message(&m)==0);
    m.is_remote=1; assert(capabilities_handle_message(&m)==-1);
    c.op=CAPABILITIES_CMD_REGISTER; m=msg_req(&c,sizeof(c));
        assert(capabilities_handle_message(&m)==-1);
    assert(capabilities_count(capabilities_module_state())==1);

    registry_init(registry_module_state());
    RegistryCmdMsg r; memset(&r,0,sizeof(r)); r.magic=REGISTRY_CMD_MAGIC;
        r.op=REGISTRY_CMD_REGISTER;
    strcpy(r.name,"entry_one"); strcpy(r.owner,"owner_one"); r.value=7; r.enabled=1;
    m=msg_req(&r,sizeof(r)); assert(registry_handle_message(&m)==0);
    assert(registry_lookup(registry_module_state(),"entry_one")->value==7);
    r.op=REGISTRY_CMD_QUERY; m=msg_req(&r,sizeof(r)); assert(registry_handle_message(&m)==0);
    r.magic=0; m=msg_req(&r,sizeof(r)); assert(registry_handle_message(&m)==-1);

    theory_of_mind_init(theory_of_mind_module_state());
    TheoryOfMindCmdMsg t; memset(&t,0,sizeof(t)); t.magic=THEORY_OF_MIND_CMD_MAGIC;
    t.op=THEORY_OF_MIND_CMD_REGISTER_AGENT; strcpy(t.agent_name,"peer");
    m=msg_req(&t,sizeof(t)); assert(theory_of_mind_handle_message(&m)==0);
    assert(theory_of_mind_handle_message(&m)==-1);
    t.op=THEORY_OF_MIND_CMD_ADD_BELIEF; strcpy(t.text,"sky_is_blue");
    t.value=TOM_BELIEF_TRUE; t.confidence=0.8f; m=msg_req(&t,sizeof(t));
    assert(theory_of_mind_handle_message(&m)==0);
    t.confidence=NAN; memset(t.text,0,sizeof(t.text)); strcpy(t.text,"bad");
        m=msg_req(&t,sizeof(t));
    assert(theory_of_mind_handle_message(&m)==-1);
    assert(tom_count_beliefs(theory_of_mind_module_state())==1);
    t.op=THEORY_OF_MIND_CMD_ADD_GOAL; memset(t.text,0,sizeof(t.text)); strcpy(t.text,"learn");
        m=msg_req(&t,sizeof(t));
    assert(theory_of_mind_handle_message(&m)==0);
    t.op=THEORY_OF_MIND_CMD_QUERY_BELIEF; memset(t.text,0,sizeof(t.text));
        strcpy(t.text,"sky_is_blue"); m=msg_req(&t,sizeof(t));
    assert(theory_of_mind_handle_message(&m)==0);

    world_model_init(world_model_module_state());
    WorldModelCmdMsg w; memset(&w,0,sizeof(w)); w.magic=WORLD_MODEL_CMD_MAGIC;
    w.op=WORLD_MODEL_CMD_OBSERVE; strcpy(w.name,"cup"); strcpy(w.type_or_relation,"object");
    w.confidence=0.9f; m=msg_req(&w,sizeof(w)); assert(world_model_handle_message(&m)==0);
    assert(world_model_handle_message(&m)==-1);
    w.op=WORLD_MODEL_CMD_ADD_RELATION; memset(w.type_or_relation,0,sizeof(w.type_or_relation));
        strcpy(w.type_or_relation,"on"); strcpy(w.to,"table");
    w.confidence=1.5f; m=msg_req(&w,sizeof(w)); assert(world_model_handle_message(&m)==-1);
    assert(world_model_module_state()->relation_count==0);
    w.confidence=0.7f; m=msg_req(&w,sizeof(w)); assert(world_model_handle_message(&m)==0);
    w.op=WORLD_MODEL_CMD_QUERY_ENTITY; m=msg_req(&w,sizeof(w));
        assert(world_model_handle_message(&m)==0);

    error_init(error_module_state()); errors_init(errors_module_state());
    ErrorCmdMsg e; memset(&e,0,sizeof(e)); e.magic=ERROR_CMD_MAGIC; e.op=ERROR_CMD_QUERY;
    m=msg_req(&e,sizeof(e)); assert(error_handle_message(&m)==-1);
    e.op=ERROR_CMD_SET; strcpy(e.message,"io failed"); e.code=AGI_ERR_IO; m=msg_req(&e,sizeof(e));
    assert(error_handle_message(&m)==0); assert(error_handle_message(&m)==-1);
    e.op=ERROR_CMD_CLEAR; m=msg_req(&e,sizeof(e)); assert(error_handle_message(&m)==0);
    ErrorsCmdMsg es; memset(&es,0,sizeof(es)); es.magic=ERRORS_CMD_MAGIC; es.op=ERRORS_CMD_LOG;
    strcpy(es.message,"first"); es.code=AGI_ERR_INVALID; m=msg_req(&es,sizeof(es));
    assert(errors_handle_message(&m)==0); assert(errors_count(errors_module_state())==1);
    es.op=ERRORS_CMD_QUERY; m=msg_req(&es,sizeof(es)); assert(errors_handle_message(&m)==0);
    es.op=ERRORS_CMD_CLEAR; m=msg_req(&es,sizeof(es)); assert(errors_handle_message(&m)==0);
    assert(errors_count(errors_module_state())==0);
    /* distinct contracts: clearing log never touched error slot */
    e.op=ERROR_CMD_SET; m=msg_req(&e,sizeof(e)); assert(error_handle_message(&m)==0);
    es.op=ERRORS_CMD_CLEAR; m=msg_req(&es,sizeof(es)); assert(errors_handle_message(&m)==0);
    assert(error_has_error(error_module_state()));

    printf("test_supporting_handlers: OK\n");
    return 0;
}
