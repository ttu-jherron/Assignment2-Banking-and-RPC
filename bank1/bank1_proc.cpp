#include <cstdio>
#include "bank1.h"

// Match names/signatures in bank1_svc.c
extern "C" int* b1_ping_B_VERS_svc(struct svc_req* /*rqstp*/) {
    static int ok = 1;
    fprintf(stderr, "[BANK1] B1_ping called\n");
    return &ok;
}

extern "C" int* b1_credit_B_VERS_svc(char* /*account*/, int /*amount_cents*/, struct svc_req* /*rqstp*/) {
    static int notimpl = -1;
    fprintf(stderr, "[BANK1] B1_credit called (stub)\n");
    return &notimpl;
}

extern "C" int* b1_debit_B_VERS_svc(char* /*account*/, int /*amount_cents*/, struct svc_req* /*rqstp*/) {
    static int notimpl = -1;
    fprintf(stderr, "[BANK1] B1_debit called (stub)\n");
    return &notimpl;
}
