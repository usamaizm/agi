#ifndef TRACE_CONTEXT_H
#define TRACE_CONTEXT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define TRACE_MAX_SPANS 96
#define TRACE_ID_TEXT 64
#define TRACE_OP_TEXT 80
typedef enum { TRACE_SPAN_OPEN=0, TRACE_SPAN_OK, TRACE_SPAN_ERROR } TraceSpanStatus;
typedef struct { uint32_t id,parent_id; char operation[TRACE_OP_TEXT]; uint64_t started_at_ms,ended_at_ms; TraceSpanStatus status; bool finished; } TraceSpan;
typedef struct { char trace_id[TRACE_ID_TEXT]; TraceSpan spans[TRACE_MAX_SPANS]; size_t count; uint64_t rejected; } TraceContext;
bool trace_context_init(TraceContext *trace,const char *trace_id);
uint32_t trace_span_start(TraceContext *trace,uint32_t parent_id,const char *operation,uint64_t now_ms);
bool trace_span_finish(TraceContext *trace,uint32_t span_id,bool success,uint64_t now_ms);
const TraceSpan *trace_span_get(const TraceContext *trace,uint32_t span_id);
bool trace_span_duration(const TraceSpan *span,uint64_t *duration_ms);
#endif
