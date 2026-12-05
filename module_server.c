#include "module_server.h"
#include "microkernel.h"

#include "kernel.h"
#include "modules.h"
#include "server.h"
#include "context.h"

#include "ai.h"
#include "brain.h"
#include "identity.h"
#include "knowledge.h"
#include "knowledge_graph_module.h"
#include "cognition.h"
#include "vocabulary.h"
#include "reasoning.h"
#include "language.h"
#include "emotion.h"
#include "heart.h"
#include "soul.h"
#include "goal.h"
#include "goals.h"

#include "io.h"
#include "vision.h"
#include "hearing.h"
#include "speech.h"
#include "network.h"
#include "motor.h"

#include "vitals.h"
#include "spawn.h"
#include "reproduction.h"

#include "creativity.h"
#include "intuition.h"
#include "confusion.h"
#include "consolidation.h"
#include "meta_reasoning.h"
#include "thinking.h"
#include "gut.h"

#include "learning.h"
#include "learn.h"
#include "adapt.h"
#include "evolve.h"
#include "metaprogramming.h"
#include "attention.h"
#include "void.h"

#include "advanced_reasoning.h"
#include "programming.h"
#include "stream.h"

#include "time_module.h"
#include "history.h"
#include "encrypt.h"
#include "decrypt.h"
#include "translate.h"
#include "read.h"
#include "write.h"
#include "date.h"
#include "notes.h"
#include "backup.h"
#include "organize.h"

#include "cli.h"
#include "command.h"
#include "shell.h"
#include "terminal.h"
#include "run.h"
#include "make.h"
#include "create.h"
#include "cleanup.h"
#include "tui.h"

#include "ipc.h"
#include "ports.h"
#include "pipes.h"
#include "pipe.h"
#include "pipeline.h"
#include "pipelines.h"

#include "internet.h"
#include "agi.h"

#include "error.h"
#include "errors.h"
#include "agent.h"
#include "agents.h"
#include "log.h"
#include "logs.h"

#include <stdio.h>

void register_all_modules(void) {
    module_registry_register_all();
    printf("[ModuleServer] Registered all modules.\n");
}