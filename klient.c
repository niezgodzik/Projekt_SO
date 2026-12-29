// Klient - przychodzi do banku, pobiera bilet i zalatwia sprawe

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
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

int wylosuj_stanowisko(void)
{
    int los = rand() % 100;

    if (los < 60)
        return KASA;
    if (los < 80)
        return DKI;
    if (los < 90)
        return DKZ;
    return EKH;
}

int pobierz_bilet(int stanowisko)
{
    struct komunikat kom;

    kom.mtype = TYP_AUTOMATU;
    kom.pid_klienta = getpid();
    kom.stanowisko = stanowisko;
    kom.nr_biletu = 0;
    wyslij(KOL_PROSBY, &kom);
    odbierz(KOL_ODPOWIEDZI, getpid(), &kom);

    return kom.nr_biletu;
}

void czekaj_na_obsluge(void)
{
    struct komunikat kom;

    odbierz(KOL_ODPOWIEDZI, getpid(), &kom);
}

int main()
{
    struct stan_banku *bank;
    int stanowisko;
    int nr_biletu;
    char tekst[100];

    srand(time(NULL) + getpid());
    stanowisko = wylosuj_stanowisko();

    bank = dolacz_ipc();
    sprintf(tekst, "Klient %d: przychodzi, cel: %s", getpid(), nazwy[stanowisko]);
    zapisz_log(tekst);

    wejdz_do_banku(bank);
    nr_biletu = pobierz_bilet(stanowisko);
    sprintf(tekst, "Klient %d: ma bilet %s nr %d", getpid(), nazwy[stanowisko], nr_biletu);
    zapisz_log(tekst);

    if (stanowisko == KASA)
        czekaj_na_obsluge();
    else
        sleep(1);
    wyjdz_z_banku(bank);

    odlacz_pamiec(bank);
    return 0;
}
