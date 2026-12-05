#ifndef ECC_H
#define ECC_H

#define MAX_CORRECTIONS 64
#define MAX_ISSUE_LEN 256

typedef enum {
    severity_info,
    severity_warning,
    severity_error
} issue_severity;

typedef struct {
    char description[MAX_ISSUE_LEN];
    issue_severity severity;
    int web_node_index;
    char suggested_fix[MAX_ISSUE_LEN];
} web_issue;

void ecc_init(void);
int  ecc_audit_web(web_issue* issues, int max_issues);
int  ecc_check_consistency(void);
void ecc_apply_fix(const web_issue* issue);
void ecc_report(int show_all);

#endif
