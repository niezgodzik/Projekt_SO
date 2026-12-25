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

    if (argc != 2 || (nr = atoi(argv[1])) < 0 || nr > 1) {
        fprintf(stderr, "Uzycie: ./biletomat nr_automatu (0-1)\n");
        exit(1);
    }

    bank = dolacz_ipc();
    printf("Biletomat %d: start\n", nr + 1);

    odlacz_pamiec(bank);
    return 0;
}
