#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <cstdint>
#include <iostream>
#include <sstream>
#include "virtual_bank.h"

// dollars string -> cents (int). Accepts "100" or "100.25".
// Minimal parser with sign handling and up to 2 fractional digits.
static bool dollars_to_cents(const std::string& s, int& out) {
    // simple parser: up to 2 decimal places
    long sign = 1;
    size_t i = 0;
    if (s[i] == '+') i++;
    else if (s[i] == '-') { sign = -1; i++; }

    long dollars = 0, cents = 0;
    bool seen_dot = false; int cent_digits = 0;

    for (; i < s.size(); ++i) {
        char c = s[i];
        if (c == '.') {
            if (seen_dot) return false;
            seen_dot = true;
        } else if (c >= '0' && c <= '9') {
            if (!seen_dot) {
                dollars = dollars * 10 + (c - '0');
                if (dollars > 2000000000L) return false; // guard
            } else {
                if (cent_digits < 2) {
                    cents = cents * 10 + (c - '0');
                    cent_digits++;
                } else {
                    // more than 2 decimals not allowed
                    return false;
                }
            }
        } else {
            return false;
        }
    }
    if (cent_digits == 0 && seen_dot) cents = 0;
    if (cent_digits == 1) cents *= 10; // "100.5" -> 10050
    long total = sign * (dollars * 100 + cents);
    if (total > INT32_MAX || total < INT32_MIN) return false;
    out = static_cast<int>(total);
    return true;
}

// Basic usage information printed on invalid args.
static void usage(const char* argv0) {
    std::fprintf(stderr,
        "Usage:\n"
        "  %s <vb-host>\n\n"
        "Then enter commands on stdin:\n"
        "  credit <account> <amount-dollars>\n"
        "  debit  <account> <amount-dollars>\n"
        "  transfer <from> <to> <amount-dollars>\n"
        "Examples:\n"
        "  credit A12345 100\n"
        "  transfer A12345 B12345 25.50\n", argv0);
}

int main(int argc, char** argv) {
    // Require middleware hostname
    if (argc < 2) { usage(argv[0]); return 1; }
    const char* host = argv[1];

    // Create ONC RPC client to the middleware service
    CLIENT* clnt = clnt_create(host, VIRTUAL_BANK_PROG, VIRTUAL_BANK_VERS, "netpath");
    if (!clnt) { clnt_pcreateerror(host); return 2; }

    // quick ping
    if (int* r = vb_ping_VB_VERS(clnt)) {
        std::cout << "[CLIENT] VB_ping = " << *r << std::endl;
    } else {
        clnt_perror(clnt, "VB_ping failed");
    }

    // Simple REPL reading commands from stdin
    std::string line;
    std::cout << ">> ";
    while (std::getline(std::cin, line)) {
        std::istringstream iss(line);
        std::string cmd; iss >> cmd;
        if (cmd.empty()) { std::cout << ">> "; continue; }
        if (cmd == "quit" || cmd == "exit") break;

        if (cmd == "credit") {
            std::string acct, amt_str;
            iss >> acct >> amt_str;
            int cents;
            // Validate input and convert to cents
            if (acct.empty() || !dollars_to_cents(amt_str, cents) || cents <= 0) {
                std::cout << "ERR usage: credit <account> <amount>\n>> ";
                continue;
            }
            // Forward to middleware RPC
            int* res = vb_credit_VB_VERS((char*)acct.c_str(), cents, clnt);
            if (!res) clnt_perror(clnt, "VB_credit"); else std::cout << "status=" << *res << "\n";
        } else if (cmd == "debit") {
            std::string acct, amt_str;
            iss >> acct >> amt_str;
            int cents;
            if (acct.empty() || !dollars_to_cents(amt_str, cents) || cents <= 0) {
                std::cout << "ERR usage: debit <account> <amount>\n>> ";
                continue;
            }
            int* res = vb_debit_VB_VERS((char*)acct.c_str(), cents, clnt);
            if (!res) clnt_perror(clnt, "VB_debit"); else std::cout << "status=" << *res << "\n";
        } else if (cmd == "transfer") {
            std::string from, to, amt_str;
            iss >> from >> to >> amt_str;
            int cents;
            if (from.empty() || to.empty() || !dollars_to_cents(amt_str, cents) || cents <= 0) {
                std::cout << "ERR usage: transfer <from> <to> <amount>\n>> ";
                continue;
            }
            // Transfer delegates to middleware which routes to banks
            int* res = vb_transfer_VB_VERS((char*)from.c_str(), (char*)to.c_str(), cents, clnt);
            if (!res) clnt_perror(clnt, "VB_transfer"); else std::cout << "status=" << *res << "\n";
        } else {
            std::cout << "Unknown command. Try: credit, debit, transfer, quit\n";
        }
        std::cout << ">> ";
    }

    // Cleanup RPC client
    clnt_destroy(clnt);
    return 0;
}
