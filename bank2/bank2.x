/* bank2.x — RPC interface for Bank2 */
const B2_PROG = 0x31000003;
const B_VERS = 1;

program BANK2_PROG {
    version BANK_VERS {
        int B2_ping(void) = 1;
        int B2_credit(string account, int amount_cents) = 2;
        int B2_debit(string account, int amount_cents) = 3;
    } = B_VERS;
} = B2_PROG;
 