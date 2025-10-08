#include <cstdio>
#include "virtual_bank.h"

// Match names/signatures in virtual_bank_svc.c
extern "C" int* vb_ping_VB_VERS_svc(struct svc_req* /*rqstp*/) {
    static int ok = 1;
    fprintf(stderr, "[VB] VB_ping called\n");
    return &ok;
}

extern "C" int* vb_credit_VB_VERS_svc(char* /*account*/, int /*amount_cents*/, struct svc_req* /*rqstp*/) {
    static int notimpl = -1;
    fprintf(stderr, "[VB] VB_credit called (stub)\n");
    return &notimpl;
}

extern "C" int* vb_debit_VB_VERS_svc(char* /*account*/, int /*amount_cents*/, struct svc_req* /*rqstp*/) {
    static int notimpl = -1;
    fprintf(stderr, "[VB] VB_debit called (stub)\n");
    return &notimpl;
}

extern "C" int* vb_transfer_VB_VERS_svc(char* /*from_acct*/, char* /*to_acct*/, int /*amount_cents*/, struct svc_req* /*rqstp*/) {
    static int notimpl = -1;
    fprintf(stderr, "[VB] VB_transfer called (stub)\n");
    return &notimpl;
}
