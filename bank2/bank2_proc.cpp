#include <cstdio>
#include <cstring>
#include <sqlite3.h>
#include "bank2.h"

// Global DB handle for BANK2
static sqlite3* g_db = nullptr;

// Common error reporter for SQLite operations
static void db_fail(const char* where, int rc, const char* err = nullptr) {
    fprintf(stderr, "[BANK2][DB] %s failed (rc=%d)%s%s\n",
            where, rc, err ? ": " : "", err ? err : "");
}

// Process constructor initializes the database on server start
__attribute__((constructor))
static void bank2_startup() {
    const char* path = "bank2/bank2.db";
    int rc = sqlite3_open(path, &g_db);
    if (rc != SQLITE_OK) {
        db_fail("sqlite3_open(bank2.db)", rc, sqlite3_errmsg(g_db));
        return;
    }
    // WAL journaling for better concurrency; set a busy timeout
    sqlite3_exec(g_db, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);
    sqlite3_busy_timeout(g_db, 5000);

    // Minimal schema: single accounts table
    const char* schema =
        "BEGIN;"
        "CREATE TABLE IF NOT EXISTS accounts ("
        "  account_id TEXT PRIMARY KEY,"
        "  balance    INTEGER NOT NULL"
        ");"
        "COMMIT;";
    char* errmsg = nullptr;
    rc = sqlite3_exec(g_db, schema, nullptr, nullptr, &errmsg);
    if (rc != SQLITE_OK) {
        db_fail("schema exec", rc, errmsg);
        sqlite3_free(errmsg);
    } else {
        fprintf(stderr, "[BANK2][DB] Ready at %s\n", path);
    }
}

// Process destructor closes the database on shutdown
__attribute__((destructor))
static void bank2_shutdown() {
    if (g_db) {
        sqlite3_close(g_db);
        g_db = nullptr;
        fprintf(stderr, "[BANK2][DB] Closed\n");
    }
}

// ================== HELPERS ==================
// Transaction begin with immediate lock to avoid lost updates
static bool begin_immediate() {
    char* err = nullptr;
    int rc = sqlite3_exec(g_db, "BEGIN IMMEDIATE;", nullptr, nullptr, &err);
    if (rc != SQLITE_OK) { db_fail("BEGIN IMMEDIATE", rc, err); sqlite3_free(err); return false; }
    return true;
}
static void do_commit()  { sqlite3_exec(g_db, "COMMIT;",  nullptr, nullptr, nullptr); }
static void do_rollback(){ sqlite3_exec(g_db, "ROLLBACK;", nullptr, nullptr, nullptr); }

// Ensure account row exists before updating balance
static bool ensure_account(const char* acct) {
    static const char* SQL = "INSERT OR IGNORE INTO accounts(account_id, balance) VALUES(?, 0);";
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(g_db, SQL, -1, &st, nullptr) != SQLITE_OK) {
        db_fail("prepare ensure_account", -1, sqlite3_errmsg(g_db)); return false;
    }
    sqlite3_bind_text(st, 1, acct, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    if (rc != SQLITE_DONE) { db_fail("step ensure_account", rc, sqlite3_errmsg(g_db)); sqlite3_finalize(st); return false; }
    sqlite3_finalize(st);
    return true;
}

// Fetch current balance; non-existent accounts treated as 0
static bool get_balance(const char* acct, int& out) {
    static const char* SQL = "SELECT balance FROM accounts WHERE account_id=?;";
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(g_db, SQL, -1, &st, nullptr) != SQLITE_OK) {
        db_fail("prepare get_balance", -1, sqlite3_errmsg(g_db)); return false;
    }
    sqlite3_bind_text(st, 1, acct, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        out = sqlite3_column_int(st, 0);
        sqlite3_finalize(st);
        return true;
    } else if (rc == SQLITE_DONE) {
        out = 0; // not found → treat as 0
        sqlite3_finalize(st);
        return true;
    } else {
        db_fail("step get_balance", rc, sqlite3_errmsg(g_db));
        sqlite3_finalize(st);
        return false;
    }
}

// Apply delta to the balance within a transaction
static bool update_balance(const char* acct, int delta) {
    static const char* SQL = "UPDATE accounts SET balance = balance + ? WHERE account_id=?;";
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(g_db, SQL, -1, &st, nullptr) != SQLITE_OK) {
        db_fail("prepare update_balance", -1, sqlite3_errmsg(g_db)); return false;
    }
    sqlite3_bind_int(st, 1, delta);
    sqlite3_bind_text(st, 2, acct, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    if (rc != SQLITE_DONE) { db_fail("step update_balance", rc, sqlite3_errmsg(g_db)); sqlite3_finalize(st); return false; }
    sqlite3_finalize(st);
    return true;
}

// returns: 1 = OK, 2 = INSUFFICIENT_FUNDS, -1 = DB_ERROR
// Debit checks available balance; credit applies delta directly
static int apply_delta_txn(const char* acct, int delta) {
    if (!begin_immediate()) return -1;

    if (!ensure_account(acct)) { do_rollback(); return -1; }

    if (delta < 0) {
        int bal = 0;
        if (!get_balance(acct, bal)) { do_rollback(); return -1; }
        if (bal < -delta) { do_rollback(); return 2; }
    }

    if (!update_balance(acct, delta)) { do_rollback(); return -1; }

    do_commit();
    return 1;
}

// ================== RPC HANDLERS ==================
// Simple ping for liveness checks
extern "C" int* b2_ping_B_VERS_svc(struct svc_req* /*rqstp*/) {
    static int ok = 1;
    fprintf(stderr, "[BANK2] B2_ping called\n");
    return &ok;
}

// Credit endpoint: validate input then apply positive delta
extern "C" int* b2_credit_B_VERS_svc(char* account, int amount_cents, struct svc_req* /*rqstp*/) {
    static int status = -1;
    fprintf(stderr, "[BANK2] credit(%s, %d)\n", account ? account : "(null)", amount_cents);
    if (!account || amount_cents <= 0) { status = -1; return &status; }
    status = apply_delta_txn(account, amount_cents);
    return &status;
}

// Debit endpoint: validate input then apply negative delta with funds check
extern "C" int* b2_debit_B_VERS_svc(char* account, int amount_cents, struct svc_req* /*rqstp*/) {
    static int status = -1;
    fprintf(stderr, "[BANK2] debit(%s, %d)\n", account ? account : "(null)", amount_cents);
    if (!account || amount_cents <= 0) { status = -1; return &status; }
    status = apply_delta_txn(account, -amount_cents);
    return &status;
}
