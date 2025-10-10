/* bank2.x — RPC interface for Bank2 */

/* Program number and version for Bank2 RPC */
const B2_PROG = 0x31000003;
const B_VERS = 1;

/* RPC program declaration with three simple operations */
program BANK2_PROG {
    version BANK_VERS {
        /* Health check to verify server is reachable */
        int B2_ping(void) = 1;
        /* Credit increases account balance by amount_cents */
        int B2_credit(string account, int amount_cents) = 2;
        /* Debit decreases account balance by amount_cents */
        int B2_debit(string account, int amount_cents) = 3;
    } = B_VERS;
} = B2_PROG;
