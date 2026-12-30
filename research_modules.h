#ifndef RESEARCH_MODULES_H
#define RESEARCH_MODULES_H

/* Deterministic, caller-driven research platform primitives.
 * All storage is fixed-capacity and owned by the caller. No API fabricates
 * observations, metrics, outcomes, rewards, or external I/O. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RM_CAPACITY 64
#define RM_TEXT 128
#define RM_QUEUE_CAPACITY 32

typedef enum { RM_SOURCE_OBSERVATION=1, RM_SOURCE_INFERENCE, RM_SOURCE_ASSUMPTION,
    RM_SOURCE_EXTERNAL } RmSourceKind;
typedef struct { uint32_t id; RmSourceKind kind; float confidence; bool verified;
    char source[RM_TEXT]; char evidence[RM_TEXT]; } RmProvenance;
typedef struct { RmProvenance items[RM_CAPACITY]; size_t count; uint32_t next_id; } ProvenanceState;
void provenance_init(ProvenanceState *s);
uint32_t provenance_add(ProvenanceState *s, RmSourceKind kind, float confidence, const char *source,
    const char *evidence);
const RmProvenance *provenance_get(const ProvenanceState *s, uint32_t id);
bool provenance_set_verified(ProvenanceState *s, uint32_t id, bool verified);

typedef enum { RM_ASSERTION_ACTIVE=1, RM_ASSERTION_DISPUTED, RM_ASSERTION_RETRACTED
    } RmAssertionStatus;
typedef struct { char subject[RM_TEXT], predicate[RM_TEXT], object[RM_TEXT]; uint32_t provenance_id;
    RmAssertionStatus status; } RmAssertion;
typedef struct { RmAssertion items[RM_CAPACITY]; size_t count; } KnowledgeStoreState;
void knowledge_store_init(KnowledgeStoreState *s);
int knowledge_store_put(KnowledgeStoreState *s, const char *subject, const char *predicate,
    const char *object, uint32_t provenance_id);
const RmAssertion *knowledge_store_get(const KnowledgeStoreState *s, size_t index);
int knowledge_store_set_status(KnowledgeStoreState *s, size_t index, RmAssertionStatus status);

typedef enum { RM_ACTION_READ=1, RM_ACTION_WRITE, RM_ACTION_NETWORK, RM_ACTION_SELF_MODIFY,
    RM_ACTION_EXECUTE } RmAction;
typedef struct { bool enabled; bool allow_read, allow_write, allow_network, allow_self_modify,
    allow_execute; uint32_t denied; } SafetyGateState;
void safety_gate_init(SafetyGateState *s);
bool safety_gate_check(SafetyGateState *s, RmAction action);

typedef struct { char name[RM_TEXT]; double value; uint64_t sample_id; } RmMetric;
typedef struct { RmMetric items[RM_CAPACITY]; size_t count; } EvaluationState;
void evaluation_init(EvaluationState *s);
int evaluation_record(EvaluationState *s, const char *name, double measured_value,
    uint64_t sample_id);
const RmMetric *evaluation_get(const EvaluationState *s, size_t index);

typedef struct { uint32_t id; char hypothesis[RM_TEXT]; double predicted; bool outcome_recorded;
    double observed; } RmExperiment;
typedef struct { RmExperiment items[RM_CAPACITY]; size_t count; uint32_t next_id; } ExperimentState;
void experiment_init(ExperimentState *s);
uint32_t experiment_begin(ExperimentState *s, const char *hypothesis, double predicted);
bool experiment_record_outcome(ExperimentState *s, uint32_t id, double observed);

typedef struct { uint64_t id; uint64_t timestamp; char modality[32]; char source[RM_TEXT];
    char data_ref[RM_TEXT]; bool valid; } RmObservation;
typedef struct { RmObservation items[RM_CAPACITY]; size_t count; } PerceptionState;
void perception_init(PerceptionState *s);
int perception_submit(PerceptionState *s, uint64_t id, uint64_t timestamp, const char *modality,
    const char *source, const char *data_ref, bool valid);
const RmObservation *perception_get(const PerceptionState *s, size_t index);

typedef enum { RM_TASK_PENDING=1, RM_TASK_READY, RM_TASK_RUNNING, RM_TASK_DONE, RM_TASK_FAILED
    } RmTaskStatus;
typedef struct { uint32_t id, depends_on; char description[RM_TEXT]; RmTaskStatus status;
    } RmPlanTask;
typedef struct { RmPlanTask tasks[RM_CAPACITY]; size_t count; uint32_t next_id; } PlannerState;
void planner_init(PlannerState *s);
uint32_t planner_add(PlannerState *s, const char *description, uint32_t depends_on);
bool planner_set_status(PlannerState *s, uint32_t id, RmTaskStatus status);
const RmPlanTask *planner_next_ready(const PlannerState *s);

typedef struct { double estimate, lower, upper; bool calibrated; } RmUncertainty;
bool uncertainty_set(RmUncertainty *u, double estimate, double lower, double upper,
    bool calibrated);

typedef struct { uint64_t timestamp; char subject[RM_TEXT]; char finding[RM_TEXT];
    char next_step[RM_TEXT]; } RmReflection;
typedef struct { RmReflection items[RM_CAPACITY]; size_t count; } ReflectionState;
void reflection_init(ReflectionState *s);
bool reflection_record(ReflectionState *s, uint64_t timestamp, const char *subject,
    const char *finding, const char *next_step);

typedef struct { uint32_t id; char description[RM_TEXT]; double input; double output;
    bool completed; } RmSimulation;
typedef struct { RmSimulation items[RM_CAPACITY]; size_t count; uint32_t next_id; } SimulationState;
void simulation_init(SimulationState *s);
uint32_t simulation_begin(SimulationState *s, const char *description, double input);
bool simulation_complete(SimulationState *s, uint32_t id, double output);

typedef struct { uint32_t id; char sender[32]; char recipient[32]; char payload[RM_TEXT];
    } RmMessage;
typedef struct { RmMessage items[RM_QUEUE_CAPACITY]; size_t head, count; uint32_t next_id;
    uint64_t dropped; } CommunicationState;
void communication_init(CommunicationState *s);
uint32_t communication_send(CommunicationState *s, const char *sender, const char *recipient,
    const char *payload);
bool communication_receive(CommunicationState *s, RmMessage *out);

typedef struct { uint32_t capacity, used; uint64_t rejected; } ResourceManagerState;
void resource_manager_init(ResourceManagerState *s, uint32_t capacity);
bool resource_manager_acquire(ResourceManagerState *s, uint32_t amount);
bool resource_manager_release(ResourceManagerState *s, uint32_t amount);

#endif
