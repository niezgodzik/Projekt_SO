// Klient - przychodzi do banku, pobiera bilet i zalatwia sprawe

#include <stdio.h>
#include <unistd.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

void wejdz_do_banku(struct stan_banku *bank)
{
    char tekst[100];

    opusc(SEM_WEJSCIE);

    opusc(SEM_PAMIEC);
    bank->w_budynku++;
    sprintf(tekst, "Klient %d: wchodzi, w budynku %d", getpid(), bank->w_budynku);
    zapisz_log(tekst);
    podnies(SEM_PAMIEC);
}

void wyjdz_z_banku(struct stan_banku *bank)
{
    char tekst[100];

    opusc(SEM_PAMIEC);
    bank->w_budynku--;
    sprintf(tekst, "Klient %d: wychodzi, w budynku %d", getpid(), bank->w_budynku);
    zapisz_log(tekst);
    podnies(SEM_PAMIEC);

    podnies(SEM_WEJSCIE);
}

int main()
{
    struct stan_banku *bank;
    char tekst[100];

    bank = dolacz_ipc();
    sprintf(tekst, "Klient %d: przychodzi", getpid());
    zapisz_log(tekst);

    wejdz_do_banku(bank);
    sleep(1);
    wyjdz_z_banku(bank);

    odlacz_pamiec(bank);
    return 0;
}
