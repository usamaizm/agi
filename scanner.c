#include "scanner.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

static code_map cmap;
static scanner_state sstate;

void scanner_init(void) {
    memset(&cmap, 0, sizeof(cmap));
    memset(&sstate, 0, sizeof(sstate));
}

scanner_state* scanner_get(void) {
    return &sstate;
}

static int is_c_file(const char* name) {
    size_t len = strlen(name);
    return (len > 2 && (strcmp(name + len - 2, ".c") == 0 ||
                        strcmp(name + len - 2, ".h") == 0));
}

static void trim(char* s) {
    if (!s) return;
    char* end = s + strlen(s) - 1;
    while (end >= s && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        *end = '\0';
        end--;
    }
}

void scanner_scan_all(void) {
    cmap.file_count = 0;
    cmap.function_count = 0;

#ifdef _WIN32
    WIN32_FIND_DATAA ffd;
    HANDLE hFind = FindFirstFileA("*.c", &ffd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (cmap.file_count < MAX_SCANNED_FILES) {
                safe_strcpy(cmap.files[cmap.file_count], ffd.cFileName,
                            sizeof(cmap.files[cmap.file_count]));
                cmap.file_count++;
            }
        } while (FindNextFileA(hFind, &ffd) != 0 && cmap.file_count < MAX_SCANNED_FILES);
        FindClose(hFind);
    }

    hFind = FindFirstFileA("*.h", &ffd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (cmap.file_count < MAX_SCANNED_FILES) {
                safe_strcpy(cmap.files[cmap.file_count], ffd.cFileName,
                            sizeof(cmap.files[cmap.file_count]));
                cmap.file_count++;
            }
        } while (FindNextFileA(hFind, &ffd) != 0 && cmap.file_count < MAX_SCANNED_FILES);
        FindClose(hFind);
    }
#else
    DIR* d = opendir(".");
    if (d) {
        struct dirent* de;
        while ((de = readdir(d)) != NULL && cmap.file_count < MAX_SCANNED_FILES) {
            if (is_c_file(de->d_name)) {
                safe_strcpy(cmap.files[cmap.file_count], de->d_name,
                            sizeof(cmap.files[cmap.file_count]));
                cmap.file_count++;
            }
        }
        closedir(d);
    }
#endif

    for (int f = 0; f < cmap.file_count; f++) {
        FILE* fp = fopen(cmap.files[f], "r");
        if (!fp) continue;

        char line[512];
        int lnum = 0;
        while (fgets(line, sizeof(line), fp) && cmap.function_count < MAX_SCANNED_FUNCTIONS) {
            lnum++;
            trim(line);
            if (line[0] == '\0' || line[0] == '#' || line[0] == '/' || line[0] == ';') continue;
            if (strstr(line, "//") == line || strstr(line, "/*") == line) continue;

            int is_module = 0;
            char mod_name[MAX_FUNC_NAME_LEN] = {0};
            if (strstr(line, "module_create") || strstr(line, "Module*")) {
                is_module = 1;
                char* mn = strstr(line, "\"");
                if (mn) {
                    mn++;
                    char* me = strchr(mn, '"');
                    if (me) {
                        size_t mlen = (size_t)(me - mn);
                        if (mlen < sizeof(mod_name)) {
                            strncpy(mod_name, mn, mlen);
                            mod_name[mlen] = '\0';
                        }
                    }
                }
            }

            char* fn_start = strstr(line, "void ");
            if (!fn_start) fn_start = strstr(line, "int ");
            if (!fn_start) fn_start = strstr(line, "char* ");
            if (!fn_start) fn_start = strstr(line, "float ");
            if (!fn_start) fn_start = strstr(line, "static ");
            if (!fn_start) continue;

            char* np = fn_start;
            while (*np && *np != ' ') np++;
            if (*np) np++;
            while (*np == ' ' || *np == '*') np++;
            if (*np == '\0') continue;

            char fname[MAX_FUNC_NAME_LEN] = {0};
            int fi = 0;
            while (*np && *np != '(' && *np != ' ' && *np != '\n' && fi < MAX_FUNC_NAME_LEN - 1) {
                if (*np != '*') fname[fi++] = *np;
                np++;
            }
            fname[fi] = '\0';
            if (fi == 0) continue;
            if (strcmp(fname, "if") == 0 || strcmp(fname, "for") == 0 ||
                strcmp(fname, "while") == 0 || strcmp(fname, "switch") == 0 ||
                strcmp(fname, "return") == 0) continue;

            int dupe = 0;
            for (int i = 0; i < cmap.function_count; i++) {
                if (strcmp(cmap.functions[i].name, fname) == 0) { dupe = 1; break; }
            }
            if (dupe) continue;

            int idx = cmap.function_count++;
            safe_strcpy(cmap.functions[idx].file, cmap.files[f], sizeof(cmap.functions[idx].file));
            safe_strcpy(cmap.functions[idx].name, fname, sizeof(cmap.functions[idx].name));
            cmap.functions[idx].line = lnum;
            cmap.functions[idx].is_module = is_module;
            if (is_module && mod_name[0]) {
                safe_strcpy(cmap.functions[idx].module_name, mod_name,
                            sizeof(cmap.functions[idx].module_name));
                sstate.scanned_modules++;
            }
        }
        fclose(fp);
    }

    sstate.total_functions = cmap.function_count;
}

int scanner_find_function(const char* name, scanned_function* out) {
    if (!name || !out) return 0;
    for (int i = 0; i < cmap.function_count; i++) {
        if (strcmp(cmap.functions[i].name, name) == 0) {
            *out = cmap.functions[i];
            return 1;
        }
    }
    return 0;
}

int scanner_find_module_functions(const char* module_name, scanned_function* out, int max) {
    if (!module_name || !out || max < 1) return 0;
    int count = 0;
    for (int i = 0; i < cmap.function_count && count < max; i++) {
        if (cmap.functions[i].is_module &&
            strcmp(cmap.functions[i].module_name, module_name) == 0) {
            out[count++] = cmap.functions[i];
        }
    }
    return count;
}

int scanner_has_function(const char* name) {
    if (!name) return 0;
    for (int i = 0; i < cmap.function_count; i++) {
        if (strcmp(cmap.functions[i].name, name) == 0) return 1;
    }
    return 0;
}

void scanner_generate_index(const char* output_file) {
    if (!output_file) return;
    FILE* f = fopen(output_file, "w");
    if (!f) return;

    fprintf(f, "# AGI Code Index\n");
    fprintf(f, "# Generated by scanner module\n\n");
    fprintf(f, "Files: %d\n", cmap.file_count);
    fprintf(f, "Functions: %d\n\n", cmap.function_count);

    for (int i = 0; i < cmap.file_count; i++) {
        fprintf(f, "[%s]\n", cmap.files[i]);
        for (int j = 0; j < cmap.function_count; j++) {
            if (strcmp(cmap.functions[j].file, cmap.files[i]) == 0) {
                fprintf(f, "  %d: %s", cmap.functions[j].line, cmap.functions[j].name);
                if (cmap.functions[j].is_module) {
                    fprintf(f, " [module: %s]", cmap.functions[j].module_name);
                }
                fprintf(f, "\n");
            }
        }
        fprintf(f, "\n");
    }
    fclose(f);
}

const code_map* scanner_get_map(void) {
    return &cmap;
}
