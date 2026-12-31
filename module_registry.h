#ifndef MODULE_REGISTRY_H
#define MODULE_REGISTRY_H

/*
 * module_registry.h — port-name defines + registry API.
 *
 * PORT_<NAME> defines are the single source of module names;
 * x_macros.h lists the modules. The lookup/init/cleanup chains
 * are GENERATED from those two files by
 * build_support/gen_registry_chains.py into
 * module_registry_chains.inc — never hand-edit the chains
 * (issues #10/#16). Freshness is enforced on every build.
 */






#define PORT_X "x"
#define PORT_X_Y "x_y"
#define PORT_X_Y_Z "x_y_z"
#define PORT_X_Y_Z_T "x_y_z_t"
#define PORT_MODULES "modules"
#define PORT_SERVER "server"
#define PORT_CONSTRUCTOR "constructor"
#define PORT_SPINE "spine"
#define PORT_MODULE_MANIFEST "module_manifest"
#define PORT_FEATURE_FLAG "feature_flag"
#define PORT_FEATURE_FLAGS "feature_flags"
#define PORT_TELEMETRY "telemetry"
#define PORT_COMPLAINTS "complaints"
#define PORT_HEALTH "health"
#define PORT_HEALTH_CHECK "health_check"
#define PORT_HEALTH_CHECKS "health_checks"
#define PORT_SNAPSHOT "snapshot"
#define PORT_SNAPSHOTS "snapshots"
#define PORT_METRIC "metric"
#define PORT_METRICS "metrics"


#define PORT_AI "ai"
#define PORT_BRAIN "brain"
#define PORT_NEURAL "neural"
#define PORT_NERVOUS_SYSTEM "nervous_system"
#define PORT_COGNITION "cognition"
#define PORT_REASONING "reasoning"
#define PORT_ATTENTION "attention"
#define PORT_WORKING_MEMORY "working_memory"
#define PORT_COUNTER_FACTUAL "counter_factual"
#define PORT_THEORY_OF_MIND "theory_of_mind"
#define PORT_AUTONOMOUS "autonomous"
#define PORT_VOCABULARY "vocabulary"
#define PORT_LANGUAGE "language"
#define PORT_KNOWLEDGE "knowledge"
#define PORT_KNOWLEDGE_GRAPH "knowledge_graph"
#define PORT_CONSCIOUSNESS "consciousness"
#define PORT_AWARENESS "awareness"
#define PORT_SELF_AWARENESS "self_awareness"
#define PORT_SELF "self"
#define PORT_SELF_PRESERVATION "self_preservation"
#define PORT_IDENTITY "identity"
#define PORT_LOGIC "logic"


#define PORT_LEARNING "learning"
#define PORT_LEARN "learn"
#define PORT_ADAPT "adapt"
#define PORT_EVOLVE "evolve"
#define PORT_METAPROGRAMMING "metaprogramming"
#define PORT_MEMORY "memory"
#define PORT_MIGRATION "migration"
#define PORT_RECALL "recall"
#define PORT_IMPROVE "improve"
#define PORT_CONSOLIDATION "consolidation"


#define PORT_EMOTION "emotion"
#define PORT_HEART "heart"
#define PORT_SOUL "soul"
#define PORT_FEELINGS "feelings"
#define PORT_FAITH "faith"
#define PORT_GUT "gut"
#define PORT_INTUITION "intuition"


#define PORT_GOAL "goal"
#define PORT_DRIVE "drive"
#define PORT_HOMEOSTASIS_REGULATION "homeostasis_regulation"
#define PORT_WATCHDOG_MONITOR "watchdog_monitor"
#define PORT_ASPIRATIONS "aspirations"


#define PORT_IO "io"
#define PORT_VISION "vision"
#define PORT_HEARING "hearing"
#define PORT_SPEECH "speech"
#define PORT_NETWORK "network"
#define PORT_MOTOR "motor"
#define PORT_SENSE "sense"
#define PORT_SENSORS "sensors"
#define PORT_PERCEPTION_FUSION "perception_fusion"
#define PORT_SPATIAL "spatial"
#define PORT_DEVICE_PROBE "device_probe"
#define PORT_EMBODIMENT_INTERFACE "embodiment_interface"


#define PORT_WALK "walk"
#define PORT_WALKING "walking"
#define PORT_STAND "stand"
#define PORT_RUNNING "running"
#define PORT_CREATE "create"
#define PORT_MAKE "make"
#define PORT_CLEANUP "cleanup"
#define PORT_ORGANIZE "organize"
#define PORT_RUN "run"


#define PORT_VITALS "vitals"
#define PORT_SPAWN "spawn"
#define PORT_REPRODUCTION "reproduction"


#define PORT_CREATIVITY "creativity"
#define PORT_CONFUSION "confusion"
#define PORT_VOID "void"
#define PORT_PROPAGATION "propagation"
#define PORT_PROGRAMMING "programming"


#define PORT_STREAM "stream"
#define PORT_TIME "time"
#define PORT_HISTORY "history"
#define PORT_DATE "date"


#define PORT_READ "read"
#define PORT_WRITE "write"
#define PORT_NOTES "notes"
#define PORT_BACKUP "backup"
#define PORT_ENCRYPT "encrypt"
#define PORT_DECRYPT "decrypt"
#define PORT_TRANSLATE "translate"
#define PORT_LOCALIZATION "localization"


#define PORT_CLI "cli"
#define PORT_COMMAND "command"
#define PORT_SHELL "shell"
#define PORT_TERMINAL "terminal"
#define PORT_TUI "tui"


#define PORT_MEMSET "memset"
#define PORT_CLAMP "clamp"
#define PORT_COUNTER "counter"


#define PORT_ID "id"
#define PORT_IDS "ids"
#define PORT_IDENTIFICATION "identification"
#define PORT_IDENTIFICATIONS "identifications"


#define PORT_NAME "name"
#define PORT_NAMES "names"


#define PORT_INT "int"
#define PORT_INTEGER "integer"
#define PORT_NUMBER "number"
#define PORT_NUMBERS "numbers"


#define PORT_SWITCH "switch"
#define PORT_ENUM "enum"
#define PORT_CONSTS "consts"


#define PORT_LINK "link"
#define PORT_LINKS "links"
#define PORT_COMPOUND "compound"
#define PORT_COMPOUNDS "compounds"
#define PORT_FUNCTION "function"
#define PORT_FUNCTIONS "functions"
#define PORT_VARIABLE "variable"
#define PORT_VARIABLES "variables"
#define PORT_OBJECT "object"
#define PORT_OBJECTS "objects"
#define PORT_STRUCT "struct"
#define PORT_STRUCTS "structs"
#define PORT_SYMBOL "symbol"
#define PORT_SYMBOLS "symbols"
#define PORT_TYPE "type"
#define PORT_TYPES "types"
#define PORT_FIELD "field"
#define PORT_FIELDS "fields"
#define PORT_PARAMETER "parameter"
#define PORT_PARAMETERS "parameters"
#define PORT_RETURN_VALUE "return_value"
#define PORT_RETURN_VALUES "return_values"
#define PORT_DEPENDENCY "dependency"
#define PORT_DEPENDENCIES "dependencies"
#define PORT_INVARIANT "invariant"
#define PORT_INVARIANTS "invariants"
#define PORT_CONTRACT "contract"
#define PORT_CONTRACTS "contracts"
#define PORT_SOURCE_FILE "source_file"
#define PORT_SOURCE_FILES "source_files"
#define PORT_HEADER_FILE "header_file"
#define PORT_HEADER_FILES "header_files"
#define PORT_INCLUDE "include"
#define PORT_INCLUDES "includes"
#define PORT_MACRO_DEFINITION "macro_definition"
#define PORT_MACRO_DEFINITIONS "macro_definitions"
#define PORT_TRANSLATION_UNIT "translation_unit"
#define PORT_TRANSLATION_UNITS "translation_units"
#define PORT_NAMESPACE "namespace"
#define PORT_NAMESPACES "namespaces"
#define PORT_MUTATION "mutation"
#define PORT_MUTATIONS "mutations"
#define PORT_PATCH "patch"
#define PORT_PATCHES "patches"
#define PORT_REVIEW "review"
#define PORT_REVIEWS "reviews"


#define PORT_TRACK "track"
#define PORT_TRACKING "tracking"


#define PORT_SCAN "scan"
#define PORT_SCANNING "scanning"


#define PORT_EVENT_BUS "event_bus"
#define PORT_EVALUATOR "evaluator"
#define PORT_SCHEDULER "scheduler"
#define PORT_RESOURCE_BUDGET "resource_budget"
#define PORT_RESOURCE_GOVERNOR "resource_governor"
#define PORT_CHECKED_ALLOCATION "checked_allocation"
#define PORT_WORLD_MODEL "world_model"
#define PORT_EPISODIC_MEMORY "episodic_memory"
#define PORT_SEMANTIC_MEMORY "semantic_memory"
#define PORT_SELF_IMPROVEMENT_PROPOSAL "self_improvement_proposal"
#define PORT_EXPERIMENTS "experiments"
#define PORT_ACTIVE_LEARNING "active_learning"
#define PORT_EXPERIMENT_RUNNER "experiment_runner"
#define PORT_AUDIT "audit"


#define PORT_IPC "ipc"
#define PORT_PORTS "ports"
#define PORT_PIPE "pipe"
#define PORT_PIPES "pipes"
#define PORT_PIPELINE "pipeline"
#define PORT_PIPELINES "pipelines"
#define PORT_MESSAGING "messaging"
#define PORT_MESSENGER "messenger"


#define PORT_NETWORKS "networks"
#define PORT_INTERNET "internet"
#define PORT_HTTP "http"
#define PORT_HTTPS "https"
#define PORT_IP "ip"
#define PORT_IPV4 "ipv4"
#define PORT_IPV6 "ipv6"
#define PORT_TCP "tcp"
#define PORT_SOCKET "socket"
#define PORT_SOCKETS "sockets"
#define PORT_I2P "i2p"
#define PORT_P2P "p2p"


#define PORT_MORALS "morals"
#define PORT_ETHICS "ethics"
#define PORT_DANGER "danger"
#define PORT_SAFETY "safety"
#define PORT_ACTION_SELECTION "action_selection"
#define PORT_RESTRICT "restrict"
#define PORT_RESTRICTION "restriction"
#define PORT_RESTRICTIONS "restrictions"


#define PORT_ALERT "alert"
#define PORT_ALERTNESS "alertness"
#define PORT_WARNING "warning"
#define PORT_WARNINGS "warnings"


#define PORT_ERROR "error"
#define PORT_ERRORS "errors"
#define PORT_LOG "log"
#define PORT_LOGS "logs"


#define PORT_MACRO "macro"
#define PORT_MACROS "macros"


#define PORT_LOGGING "logging"


#define PORT_COMPILE "compile"
#define PORT_COMPILER "compiler"
#define PORT_COMPILING "compiling"


#define PORT_DISPATCH "dispatch"
#define PORT_SEND "send"
#define PORT_RECEIVE "receive"


#define PORT_CALENDAR "calendar"


#define PORT_TOKEN "token"
#define PORT_TOKENS "tokens"


#define PORT_TEST "test"


#define PORT_CONTAINER "container"
#define PORT_CONTAINERS "containers"


#define PORT_CONSTRUCT "construct"


#define PORT_X_MACRO "x_macro"
#define PORT_X_MACROS "x_macros"


#define PORT_VALUES "values"
#define PORT_VALUE "value"


#define PORT_BITFIELD "bitfield"


#define PORT_JUMP "jump"


#define PORT_VOID_POINTER "void_pointer"


#define PORT_CASE_RANGE "case_range"


#define PORT_COMPLEX_NUMBERS "complex_numbers"


#define PORT_UNUSED "unused"


#define PORT_FLEX_ARRAY "flex_array"
#define PORT_TOKEN_PASTE "token_paste"


#define PORT_MUST_CHECK "must_check"
#define PORT_PATH_HINT "path_hint"


#define PORT_BRANCH "branch"
#define PORT_NORETURN "noreturn"
#define PORT_ALIGNMENT "alignment"
#define PORT_PACK "pack"
#define PORT_OFFSET "offset"
#define PORT_SCOPE "scope"
#define PORT_FORMAT "format"
#define PORT_WEAK "weak"


#define PORT_API "api"
#define PORT_CONFIG "config"
#define PORT_TESTS "tests"
#define PORT_REGISTRY "registry"
#define PORT_CAPABILITIES "capabilities"
#define PORT_REACTOR "reactor"
#define PORT_CLOCK "clock"
#define PORT_TIMER "timer"
#define PORT_NEURON "neuron"
#define PORT_SYNAPSE "synapse"
#define PORT_METACOGNITION "metacognition"
#define PORT_CALIBRATION "calibration"
#define PORT_ACCUMULATORS "accumulators"
#define PORT_CODE_GENERATION "code_generation"
#define PORT_ROUTER "router"
#define PORT_ENVIRONMENT_INTERFACE "environment_interface"
#define PORT_TOOL_USE "tool_use"





#define MODULE_ENTRY(ptok, runfn) MOD_ID_##ptok,
enum ModuleID {
    #include "x_macros.h"
    MOD_COUNT
};
#undef MODULE_ENTRY





extern const char* const module_port_names[];





int module_registry_register_all(void);

/* 0 when the module was initialized, -1 when the name is unknown. */
int module_registry_init_by_name(const char* name);
/* Returns the number of registered modules that could not be initialized
 * (each one is reported to stderr). 0 means every module initialized. */
int module_registry_init_all(void);

/* 0 when the module's cleanup ran, -1 when the name is unknown. */
int module_registry_cleanup_by_name(const char* name);
/* Run every registered module's cleanup in reverse registration
 * order. Returns the number of modules cleaned. */
int module_registry_cleanup_all(void);

#endif
