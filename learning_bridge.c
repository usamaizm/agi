#include "learning_bridge.h"
#include "learning.h"
#include "module.h"
#include <string.h>


void learning_log_experience(float input[8], float output[4], float reward) {
    LearningState* l = learning_module_state();
    if (!l) return;
    
    int ret = learning_add_experience(l, input, output, reward);
    (void)ret; 
}
