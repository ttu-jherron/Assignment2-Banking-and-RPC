/* bank1.x — RPC interface for Bank1 */
const B1_PROG = 0x31000002;
const B_VERS = 1;

program BANK1_PROG {
    version BANK_VERS {
        int B1_ping(void) = 1;
        int B1_credit(string account, int amount_cents) = 2;
        int B1_debit(string account, int amount_cents) = 3;
    } = B_VERS;
} = B1_PROG;
