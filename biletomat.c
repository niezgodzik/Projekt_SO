// Biletomat - wydaje klientom bilety do stanowisk

#include <stdio.h>
#include <stdlib.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

int main(int argc, char *argv[])
{
    struct stan_banku *bank;
    int nr;
    char tekst[100];

    if (argc != 2 || (nr = atoi(argv[1])) < 0 || nr > 1) {
        fprintf(stderr, "Uzycie: ./biletomat nr_automatu (0-1)\n");
        exit(1);
    }

    bank = dolacz_ipc();
    sprintf(tekst, "Biletomat %d: start", nr + 1);
    zapisz_log(tekst);

    odlacz_pamiec(bank);
    return 0;
}
