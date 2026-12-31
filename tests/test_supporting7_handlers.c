#include "counter_factual.h"
#include "evolve.h"
#include "self_improvement_proposal.h"
#include "programming.h"
#include "macro.h"
#include "test.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static Message req(const void*p,size_t n){Message m;memset(&m,0,sizeof(m));m.type=MSG_REQUEST;
    m.size=n;memcpy(m.data,p,n);return m;}
int main(void){
 counter_factual_init(counter_factual_module_state());
 CounterFactualCmdMsg c;memset(&c,0,sizeof(c));c.magic=COUNTER_FACTUAL_CMD_MAGIC;
     c.op=COUNTER_FACTUAL_CMD_QUERY_BEST;
 Message m=req(&c,sizeof(c));assert(counter_factual_handle_message(&m)==-1);
 c.op=COUNTER_FACTUAL_CMD_GENERATE;strcpy(c.antecedent,"rain");strcpy(c.actual,"wet");
     strcpy(c.imagined,"dry");
 m=req(&c,sizeof(c));assert(counter_factual_handle_message(&m)==0);
     assert(counter_factual_count(counter_factual_module_state())==1);
 assert(counter_factual_handle_message(&m)==-1);
     assert(counter_factual_count(counter_factual_module_state())==1);
 c.op=COUNTER_FACTUAL_CMD_MARK_USEFUL;c.index=5;m=req(&c,sizeof(c));
     assert(counter_factual_handle_message(&m)==-1);
 c.index=0;m=req(&c,sizeof(c));assert(counter_factual_handle_message(&m)==0);
 assert(counter_factual_module_state()->useful_count==1);
 c.op=COUNTER_FACTUAL_CMD_QUERY_BEST;m=req(&c,sizeof(c));m.is_remote=1;
     assert(counter_factual_handle_message(&m)==-1);
 m.is_remote=0;assert(counter_factual_handle_message(&m)==0);

 evolve_init(evolve_module_state());
 EvolveCmdMsg e;memset(&e,0,sizeof(e));e.magic=EVOLVE_CMD_MAGIC;e.op=EVOLVE_CMD_QUERY_BEST;
 m=req(&e,sizeof(e));assert(evolve_handle_message(&m)==-1);
 /* seed population size via report (contents zeroed, never fabricated) */
 EvolveReportMsg er;memset(&er,0,sizeof(er));er.population_size=2;er.mutation_rate=-1;
     er.crossover_rate=-1;er.avg_fitness=-1;er.best_fitness_ever=-1;
 memset(&m,0,sizeof(m));m.type=MSG_NOTIFY;m.size=sizeof(er);memcpy(m.data,&er,sizeof(er));
     assert(evolve_handle_message(&m)==0);
 e.op=EVOLVE_CMD_EVALUATE;e.index=0;e.fitness=NAN;m=req(&e,sizeof(e));
     assert(evolve_handle_message(&m)==-1);
 assert(evolve_module_state()->total_evaluations==0);
 e.fitness=0.4f;m=req(&e,sizeof(e));assert(evolve_handle_message(&m)==0);
 e.index=1;e.fitness=0.9f;m=req(&e,sizeof(e));assert(evolve_handle_message(&m)==0);
 e.op=EVOLVE_CMD_SELECT;m=req(&e,sizeof(e));assert(evolve_handle_message(&m)==0);
 assert(evolve_module_state()->population[0].fitness==0.9f);
 e.op=EVOLVE_CMD_QUERY_BEST;m=req(&e,sizeof(e));assert(evolve_handle_message(&m)==0);
 assert(!evolve_module_state()->self_evolve_enabled);

 self_improvement_proposal_init(self_improvement_proposal_module_state());
 SelfImprovementCmdMsg s;memset(&s,0,sizeof(s));s.magic=SELF_IMPROVEMENT_CMD_MAGIC;
     s.op=SELF_IMPROVEMENT_CMD_ADD;
 strcpy(s.target_module,"reasoning");strcpy(s.change_type,"tune");strcpy(s.rationale,"faster");
 s.expected_gain=0.2f;s.risk=0.1f;m=req(&s,sizeof(s));
     assert(self_improvement_proposal_handle_message(&m)==0);
 assert(self_improvement_proposal_module_state()->proposal_count==1);
 s.op=SELF_IMPROVEMENT_CMD_RECORD_RESULT;s.id=1;s.baseline_score=0.5f;s.candidate_score=0.9f;
     s.minimum_gain=0.1f;
 m=req(&s,sizeof(s));assert(self_improvement_proposal_handle_message(&m)==-1); /* not begun */
 s.op=SELF_IMPROVEMENT_CMD_BEGIN;m=req(&s,sizeof(s));
     assert(self_improvement_proposal_handle_message(&m)==0);
 s.op=SELF_IMPROVEMENT_CMD_RECORD_RESULT;m=req(&s,sizeof(s));
     assert(self_improvement_proposal_handle_message(&m)==0);
 assert(self_improvement_proposal_get(self_improvement_proposal_module_state(),
     1)->status==SELF_IMPROVEMENT_VALIDATED);
 s.op=SELF_IMPROVEMENT_CMD_QUERY;m=req(&s,sizeof(s));
     assert(self_improvement_proposal_handle_message(&m)==0);
 s.id=99;m=req(&s,sizeof(s));assert(self_improvement_proposal_handle_message(&m)==-1);

 programming_init(programming_module_state());
 ProgrammingCmdMsg p;memset(&p,0,sizeof(p));p.magic=PROGRAMMING_CMD_MAGIC;
     p.op=PROGRAMMING_CMD_ADD_LINE;strcpy(p.text,"x=1");
 m=req(&p,sizeof(p));assert(programming_handle_message(&m)==-1);
 p.op=PROGRAMMING_CMD_CREATE;strcpy(p.name,"demo");p.language=LANG_C;m=req(&p,sizeof(p));
     assert(programming_handle_message(&m)==0);
 assert(programming_handle_message(&m)==-1);
 p.op=PROGRAMMING_CMD_ADD_LINE;m=req(&p,sizeof(p));assert(programming_handle_message(&m)==0);
 assert(programming_module_state()->programs[0].code_lines==1);
 p.op=PROGRAMMING_CMD_SET_VARIABLE;memset(p.name,0,sizeof(p.name));strcpy(p.name,"x");
     strcpy(p.type,"float");p.value=2.5f;
 m=req(&p,sizeof(p));assert(programming_handle_message(&m)==0);
 p.op=PROGRAMMING_CMD_QUERY_VARIABLE;m=req(&p,sizeof(p));assert(programming_handle_message(&m)==0);
 memset(p.name,0,sizeof(p.name));strcpy(p.name,"missing");m=req(&p,sizeof(p));
     assert(programming_handle_message(&m)==-1);
 p.op=PROGRAMMING_CMD_STOP;p.index=0;m=req(&p,sizeof(p));assert(programming_handle_message(&m)==0);

 macro_init(macro_module_state());
 MacroCmdMsg mc;memset(&mc,0,sizeof(mc));mc.magic=MACRO_CMD_MAGIC;mc.op=MACRO_CMD_EXPAND;
 m=req(&mc,sizeof(mc));assert(macro_handle_message(&m)==-1);
 mc.op=MACRO_CMD_DEFINE;strcpy(mc.name,"MAX");strcpy(mc.params,"a,b");
     strcpy(mc.body,"((a)>(b)?(a):(b))");
 m=req(&mc,sizeof(mc));assert(macro_handle_message(&m)==0);
 mc.op=MACRO_CMD_QUERY;m=req(&mc,sizeof(mc));assert(macro_handle_message(&m)==0);
 mc.op=MACRO_CMD_EXPAND;m=req(&mc,sizeof(mc));assert(macro_handle_message(&m)==0);
 assert(macro_module_state()->expansion_count==1);
 mc.op=MACRO_CMD_UNDEF;m=req(&mc,sizeof(mc));assert(macro_handle_message(&m)==0);
 assert(macro_handle_message(&m)==-1);

 test_init(test_module_state());
 TestCmdMsg t;memset(&t,0,sizeof(t));t.magic=TEST_CMD_MAGIC;t.op=TEST_CMD_RUN_ALL;
 m=req(&t,sizeof(t));assert(test_handle_message(&m)==-1);
 /* reported-only entry via notify, then query + run skips it */
 TestReportMsg tr;memset(&tr,0,sizeof(tr));strcpy(tr.name,"reported_one");tr.passed=1;
 memset(&m,0,sizeof(m));m.type=MSG_NOTIFY;m.size=sizeof(tr);memcpy(m.data,&tr,sizeof(tr));
     assert(test_handle_message(&m)==0);
 t.op=TEST_CMD_QUERY;strcpy(t.name,"reported_one");m=req(&t,sizeof(t));
     assert(test_handle_message(&m)==0);
 memset(t.name,0,sizeof(t.name));strcpy(t.name,"nope");m=req(&t,sizeof(t));
     assert(test_handle_message(&m)==-1);
 t.op=TEST_CMD_ASSERT;t.condition=2;m=req(&t,sizeof(t));assert(test_handle_message(&m)==-1);
 t.condition=1;m=req(&t,sizeof(t));assert(test_handle_message(&m)==0);
 t.op=TEST_CMD_RUN_ALL;m=req(&t,sizeof(t));assert(test_handle_message(&m)==0);
 assert(test_module_state()->skipped==1&&test_module_state()->passed==0);
 printf("test_supporting7_handlers: OK\n");return 0;
}
