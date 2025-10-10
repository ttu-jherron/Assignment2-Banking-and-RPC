/* bank1.x — RPC interface for Bank1 */

/* Program and version identifiers for ONC RPC */
const B1_PROG = 0x31000002;
const B_VERS = 1;

/* Service definition: simple ping and balance updates */
program BANK1_PROG {
    version BANK_VERS {
        /* Liveness check */
        int B1_ping(void) = 1;
        /* Increase balance by amount_cents */
        int B1_credit(string account, int amount_cents) = 2;
        /* Decrease balance by amount_cents */
        int B1_debit(string account, int amount_cents) = 3;
    } = B_VERS;
} = B1_PROG;
