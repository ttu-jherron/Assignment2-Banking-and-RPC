/* virtual_bank.x — RPC interface for the Virtual Bank (middleware) */
const VB_PROG = 0x31000001;
const VB_VERS = 1;

program VIRTUAL_BANK_PROG {
    version VIRTUAL_BANK_VERS {
        int VB_ping(void) = 1;
        /* We’ll implement these in later milestones */
        int VB_credit(string account, int amount_cents) = 2;
        int VB_debit(string account, int amount_cents) = 3;
        int VB_transfer(string from_acct, string to_acct, int amount_cents) = 4;
    } = VB_VERS;
} = VB_PROG;
