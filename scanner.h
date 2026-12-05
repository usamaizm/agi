#ifndef SCANNER_H
#define SCANNER_H

#define MAX_SCANNED_FUNCTIONS 512
#define MAX_SCANNED_FILES 128
#define MAX_FUNC_NAME_LEN 64
#define MAX_FILE_PATH_LEN 128

typedef struct {
    char file[MAX_FILE_PATH_LEN];
    char name[MAX_FUNC_NAME_LEN];
    int line;
    int is_module;
    char module_name[MAX_FUNC_NAME_LEN];
} scanned_function;

typedef struct {
    scanned_function functions[MAX_SCANNED_FUNCTIONS];
    int function_count;
    char files[MAX_SCANNED_FILES][MAX_FILE_PATH_LEN];
    int file_count;
} code_map;

typedef struct {
    char current_focus[MAX_FUNC_NAME_LEN];
    int scanned_modules;
    int total_functions;
} scanner_state;

void scanner_init(void);
scanner_state* scanner_get(void);
void scanner_scan_all(void);
int  scanner_find_function(const char* name, scanned_function* out);
int  scanner_find_module_functions(const char* module_name, scanned_function* out, int max);
int  scanner_has_function(const char* name);
void scanner_generate_index(const char* output_file);
const code_map* scanner_get_map(void);

#endif
