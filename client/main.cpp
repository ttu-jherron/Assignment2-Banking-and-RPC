#include <cstdio>
#include <cstdlib>
#include <iostream>
#include "virtual_bank.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "Usage: %s <server-host>\n", argv[0]);
        return 1;
    }

    const char* host = argv[1];

    CLIENT* clnt = clnt_create(host, VIRTUAL_BANK_PROG, VIRTUAL_BANK_VERS, "netpath");
    if (!clnt) {
        clnt_pcreateerror(host);
        return 2;
    }

    // NOTE: vb_ping_VB_VERS takes only (CLIENT*)
    int* res = vb_ping_VB_VERS(clnt);
    if (!res) {
        clnt_perror(clnt, "VB_ping failed");
        clnt_destroy(clnt);
        return 3;
    }

    std::cout << "[CLIENT] VB_ping result = " << *res << std::endl;
    clnt_destroy(clnt);
    return 0;
}
