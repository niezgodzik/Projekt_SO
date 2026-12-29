// Klient - przychodzi do banku, pobiera bilet i zalatwia sprawe

#include <stdio.h>
#include <unistd.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

int main()
{
    struct stan_banku *bank;
    char tekst[100];

    bank = dolacz_ipc();
    sprintf(tekst, "Klient %d: przychodzi", getpid());
    zapisz_log(tekst);

    odlacz_pamiec(bank);
    return 0;
}
