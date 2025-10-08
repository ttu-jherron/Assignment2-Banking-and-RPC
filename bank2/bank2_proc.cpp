#include <cstdio>
#include "bank2.h"

// Match names/signatures in bank2_svc.c
extern "C" int* b2_ping_B_VERS_svc(struct svc_req* /*rqstp*/) {
    static int ok = 1;
    fprintf(stderr, "[BANK2] B2_ping called\n");
    return &ok;
}

extern "C" int* b2_credit_B_VERS_svc(char* /*account*/, int /*amount_cents*/, struct svc_req* /*rqstp*/) {
    static int notimpl = -1;
    fprintf(stderr, "[BANK2] B2_credit called (stub)\n");
    return &notimpl;
}

extern "C" int* b2_debit_B_VERS_svc(char* /*account*/, int /*amount_cents*/, struct svc_req* /*rqstp*/) {
    static int notimpl = -1;
    fprintf(stderr, "[BANK2] B2_debit called (stub)\n");
    return &notimpl;
}
