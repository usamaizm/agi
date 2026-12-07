#include "trace_context.h"
#include <string.h>
bool trace_context_init(TraceContext*t,const char*id){if(!t||!id||!id[0]||strlen(id)>=TRACE_ID_TEXT)return false;memset(t,0,sizeof(*t));memcpy(t->trace_id,id,strlen(id)+1);return true;}
const TraceSpan*trace_span_get(const TraceContext*t,uint32_t id){if(!t||!id)return NULL;for(size_t i=0;i<t->count;i++)if(t->spans[i].id==id)return &t->spans[i];return NULL;}
uint32_t trace_span_start(TraceContext*t,uint32_t parent,const char*op,uint64_t now){if(!t||!op||!op[0]||strlen(op)>=TRACE_OP_TEXT||t->count==TRACE_MAX_SPANS||(parent&&!trace_span_get(t,parent))){if(t)t->rejected++;return 0;}TraceSpan*s=&t->spans[t->count];memset(s,0,sizeof(*s));s->id=(uint32_t)t->count+1;s->parent_id=parent;memcpy(s->operation,op,strlen(op)+1);s->started_at_ms=now;s->status=TRACE_SPAN_OPEN;t->count++;return s->id;}
bool trace_span_finish(TraceContext*t,uint32_t id,bool ok,uint64_t now){if(!t||!id)return false;for(size_t i=0;i<t->count;i++)if(t->spans[i].id==id){TraceSpan*s=&t->spans[i];if(s->finished||now<s->started_at_ms)return false;s->ended_at_ms=now;s->status=ok?TRACE_SPAN_OK:TRACE_SPAN_ERROR;s->finished=true;return true;}return false;}
bool trace_span_duration(const TraceSpan*s,uint64_t*out){if(!s||!out||!s->finished||s->ended_at_ms<s->started_at_ms)return false;*out=s->ended_at_ms-s->started_at_ms;return true;}
