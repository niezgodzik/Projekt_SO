// Klient - przychodzi do banku, pobiera bilet i zalatwia sprawe

#include <stdio.h>
#include <unistd.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

int main()
{
    struct stan_banku *bank;

    bank = dolacz_ipc();
    printf("Klient %d: przychodzi\n", getpid());

    odlacz_pamiec(bank);
    return 0;
}
