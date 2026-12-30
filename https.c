#include "https.h"
#include <string.h>

static HTTPSState https_state = {0};

void https_init(void* state) {
    HTTPSState* h = (HTTPSState*)state;
    if (!h) return;
    memset(h, 0, sizeof(*h));
    h->verify_peer = 1; /* declared policy, not a connection claim */
}

void https_run(void* state) {
    /* No TLS transport is implemented. */
    (void)state;
}

void https_cleanup(void* state) {
    HTTPSState* h = (HTTPSState*)state;
    if (h) memset(h, 0, sizeof(*h));
}

int https_request(HTTPSState* h, const char* url, HTTPMethod method, const char* body) {
    (void)body;
    if (!h || !url || !url[0] || strlen(url) >= HTTP_MAX_URL ||
        method < HTTP_METHOD_GET || method > HTTP_METHOD_HEAD) {
        return -1;
    }
    for (const char* p = url; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c <= ' ' || c == 0x7f) return -1;
    }
    return HTTP_ERR_UNSUPPORTED;
}

static int valid_text_field(const char* text, size_t cap) {
    size_t len = 0;
    while (len < cap && text[len]) {
        unsigned char c = (unsigned char)text[len];
        if (c < ' ' || c == 0x7f) return 0;
        len++;
    }
    if (len == 0 || len == cap) return 0;
    for (size_t i = len + 1; i < cap; i++)
        if (text[i]) return 0;
    return 1;
}

static int valid_date_field(const char* text) {
    if (!valid_text_field(text, 32) || strlen(text) != 10) return 0;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            if (text[i] != '-') return 0;
        } else if (text[i] < '0' || text[i] > '9') {
            return 0;
        }
    }
    int month = (text[5] - '0') * 10 + (text[6] - '0');
    int day = (text[8] - '0') * 10 + (text[9] - '0');
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

int https_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HttpsCertMsg)) {
        return -1;
    }
    HttpsCertMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_text_field(payload.issuer, sizeof(payload.issuer)) ||
        !valid_text_field(payload.subject, sizeof(payload.subject)) ||
        !valid_date_field(payload.valid_until) ||
        (payload.verified != 0 && payload.verified != 1) ||
        https_state.cert_count < 0 ||
        https_state.cert_count >= HTTPS_MAX_CERTS) {
        return -1;
    }
    for (int i = 0; i < https_state.cert_count; i++) {
        if (strcmp(https_state.certs[i].issuer, payload.issuer) == 0 &&
            strcmp(https_state.certs[i].subject, payload.subject) == 0) {
            return -1;
        }
    }
    HTTPSCert* cert = &https_state.certs[https_state.cert_count];
    memset(cert, 0, sizeof(*cert));
    memcpy(cert->issuer, payload.issuer, sizeof(payload.issuer));
    memcpy(cert->subject, payload.subject, sizeof(payload.subject));
    memcpy(cert->valid_until, payload.valid_until,
           sizeof(payload.valid_until));
    cert->verified = payload.verified;
    https_state.cert_count++;
    return 0;
}

int https_get(HTTPSState* h, const char* url) {
    return https_request(h, url, HTTP_METHOD_GET, NULL);
}

int https_post(HTTPSState* h, const char* url, const char* body) {
    return https_request(h, url, HTTP_METHOD_POST, body);
}

HTTPSState* https_module_state(void) {
    return &https_state;
}

Module* https_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "https", &https_state, https_init, https_run, https_cleanup);
    }
    return &m;
}
