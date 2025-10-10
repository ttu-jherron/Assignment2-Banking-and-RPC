#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <rpc/rpc.h>
#include "virtual_bank.h"
#include "bank1.h"
#include "bank2.h"


// Middleware keeps persistent CLIENT* handles to Bank1 & Bank2
static CLIENT* g_bank1_clnt = nullptr;
static CLIENT* g_bank2_clnt = nullptr;

// Initialize RPC clients to downstream bank servers and set timeouts
__attribute__((constructor))
static void vb_startup() {
    
    const char* bank1_host = "localhost";
    const char* bank2_host = "localhost";

    g_bank1_clnt = clnt_create(bank1_host, BANK1_PROG, 1, "tcp");
    if (!g_bank1_clnt) {
        clnt_pcreateerror("[VB] Failed to connect to Bank1");
        exit(1);
    }

    g_bank2_clnt = clnt_create(bank2_host, BANK2_PROG, 1, "tcp");
    if (!g_bank2_clnt) {
        clnt_pcreateerror("[VB] Failed to connect to Bank2");
        exit(1);
    }
    struct timeval tv = {5, 0};
    clnt_control(g_bank1_clnt, CLSET_TIMEOUT, (char*)&tv);
    clnt_control(g_bank2_clnt, CLSET_TIMEOUT, (char*)&tv);

    fprintf(stderr, "[VB] Middleware connected to Bank1 & Bank2 RPC servers\n");
}

// Cleanup RPC clients on process exit
__attribute__((destructor))
static void vb_shutdown() {
    if (g_bank1_clnt) { clnt_destroy(g_bank1_clnt); g_bank1_clnt = nullptr; }
    if (g_bank2_clnt) { clnt_destroy(g_bank2_clnt); g_bank2_clnt = nullptr; }
    fprintf(stderr, "[VB] Middleware shutting down\n");
}


// Helper: determine which bank handles an account
enum class BankTarget { BANK1, BANK2, UNKNOWN };

// Route by account prefix: 'A' → Bank1, 'B' → Bank2
static BankTarget route_account(const char* acct) {
    if (!acct || std::strlen(acct) == 0) return BankTarget::UNKNOWN;
    if (acct[0] == 'A') return BankTarget::BANK1;
    if (acct[0] == 'B') return BankTarget::BANK2;
    return BankTarget::UNKNOWN;
}


// RPC HANDLERS
// Ping endpoint to check middleware availability
extern "C" int* vb_ping_VB_VERS_svc(struct svc_req* /*rqstp*/) {
    static int ok = 1;
    fprintf(stderr, "[VB] VB_ping called\n");
    return &ok;
}

// Debit: validate arguments, route to correct bank, propagate status
extern "C" int* vb_debit_VB_VERS_svc(char* account, int amount_cents, struct svc_req* /*rqstp*/) {
    static int status = -1;
    if (!account || amount_cents <= 0) {
        fprintf(stderr, "[VB] debit invalid args\n");
        status = -1;
        return &status;
    }

    BankTarget tgt = route_account(account);
    int* res = nullptr;

    if (tgt == BankTarget::BANK1) {
        res = b1_debit_B_VERS(account, amount_cents, g_bank1_clnt);
        fprintf(stderr, "[VB] debit -> Bank1: %s (%d)\n", account, amount_cents);
    } else if (tgt == BankTarget::BANK2) {
        res = b2_debit_B_VERS(account, amount_cents, g_bank2_clnt);
        fprintf(stderr, "[VB] debit -> Bank2: %s (%d)\n", account, amount_cents);
    } else {
        fprintf(stderr, "[VB] debit UNKNOWN account prefix: %s\n", account);
        status = -1;
        return &status;
    }

    if (!res) {
        if (tgt == BankTarget::BANK1) clnt_perror(g_bank1_clnt, "[VB] debit -> Bank1 RPC failed");
        else                          clnt_perror(g_bank2_clnt, "[VB] debit -> Bank2 RPC failed");
        status = -1;
        return &status;
    }

    status = *res;
    return &status;
}

// Credit: validate arguments, route to correct bank, propagate status
extern "C" int* vb_credit_VB_VERS_svc(char* account, int amount_cents, struct svc_req* /*rqstp*/) {
    static int status = -1;
    if (!account || amount_cents <= 0) {
        fprintf(stderr, "[VB] credit invalid args\n");
        status = -1;
        return &status;
    }

    BankTarget tgt = route_account(account);
    int* res = nullptr;

    if (tgt == BankTarget::BANK1) {
        res = b1_credit_B_VERS(account, amount_cents, g_bank1_clnt);
        fprintf(stderr, "[VB] credit -> Bank1: %s (%d)\n", account, amount_cents);
    } else if (tgt == BankTarget::BANK2) {
        res = b2_credit_B_VERS(account, amount_cents, g_bank2_clnt);
        fprintf(stderr, "[VB] credit -> Bank2: %s (%d)\n", account, amount_cents);
    } else {
        fprintf(stderr, "[VB] credit UNKNOWN account prefix: %s\n", account);
        status = -1;
        return &status;
    }

    if (!res) {
        if (tgt == BankTarget::BANK1) clnt_perror(g_bank1_clnt, "[VB] credit -> Bank1 RPC failed");
        else                          clnt_perror(g_bank2_clnt, "[VB] credit -> Bank2 RPC failed");
        status = -1;
        return &status;
    }

    status = *res;
    return &status;
}

// Transfer: debit source then credit destination; shallow rollback on credit failure
extern "C" int* vb_transfer_VB_VERS_svc(char* from_acct, char* to_acct, int amount_cents, struct svc_req* /*rqstp*/) {
    static int status = -1;

    if (!from_acct || !to_acct || amount_cents <= 0) {
        fprintf(stderr, "[VB] transfer invalid args\n");
        status = -1;
        return &status;
    }

    BankTarget from_tgt = route_account(from_acct);
    BankTarget to_tgt   = route_account(to_acct);

    if (from_tgt == BankTarget::UNKNOWN || to_tgt == BankTarget::UNKNOWN) {
        fprintf(stderr, "[VB] transfer unknown account prefix: from=%s to=%s\n", from_acct, to_acct);
        status = -1;
        return &status;
    }

    // Helper lambdas to call the correct bank
    auto do_debit = [&](const char* acct, int amt) -> int* {
        if (route_account(acct) == BankTarget::BANK1) {
            return b1_debit_B_VERS((char*)acct, amt, g_bank1_clnt);
        } else {
            return b2_debit_B_VERS((char*)acct, amt, g_bank2_clnt);
        }
    };
    auto do_credit = [&](const char* acct, int amt) -> int* {
        if (route_account(acct) == BankTarget::BANK1) {
            return b1_credit_B_VERS((char*)acct, amt, g_bank1_clnt);
        } else {
            return b2_credit_B_VERS((char*)acct, amt, g_bank2_clnt);
        }
    };

    fprintf(stderr, "[VB] transfer %s -> %s (%d)\n", from_acct, to_acct, amount_cents);

    // Step 1: debit source
    int* dres = do_debit(from_acct, amount_cents);
    if (!dres) {
        clnt_perror((from_tgt == BankTarget::BANK1 ? g_bank1_clnt : g_bank2_clnt),
                "[VB] transfer: debit RPC failed");
        status = -1;
        return &status;
    }
    if (*dres != 1) {
        // propagate bank error (e.g., insufficient funds = 2)
        fprintf(stderr, "[VB] transfer: debit failed with code %d\n", *dres);
        status = *dres;
        return &status;
    }

    // Step 2: credit destination
    int* cres = do_credit(to_acct, amount_cents);
    if (!cres) {
        clnt_perror((to_tgt == BankTarget::BANK1 ? g_bank1_clnt : g_bank2_clnt),
                "[VB] transfer: credit RPC failed");
        // best-effort rollback (credit back source)
        int* rb = do_credit(from_acct, amount_cents);
        (void)rb; // ignore result
        status = -1;
        return &status;
    }
    if (*cres != 1) {
        fprintf(stderr, "[VB] transfer: credit failed with code %d, attempting rollback\n", *cres);
        // best-effort rollback (credit back source)
        int* rb = do_credit(from_acct, amount_cents);
        (void)rb;
        status = *cres; // return bank's error code
        return &status;
    }

    status = 1; // success
    return &status;
}
