// Klient - przychodzi do banku, pobiera bilet i zalatwia sprawe

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

// zwraca 0 gdy klient wszedl, -1 gdy go nie wpuszczono
int wejdz_do_banku(struct stan_banku *bank)
{
    char tekst[100];
    char *powod = NULL;

    opusc(SEM_WEJSCIE);

    opusc(SEM_PAMIEC);
    if (time(NULL) >= bank->zamkniecie)
        powod = "bank zamkniety";
    else if (bank->zostalo[DKB] == 0 && bank->zostalo[DKZ] == 0 && bank->zostalo[EKH] == 0)
        powod = "limity urzednikow wyczerpane";

    if (powod != NULL) {
        sprintf(tekst, "Klient %d: nie wpuszczony, %s", getpid(), powod);
        zapisz_log(tekst);
        podnies(SEM_PAMIEC);
        podnies(SEM_WEJSCIE);
        return -1;
    }
    bank->w_budynku++;
    sprintf(tekst, "Klient %d: wchodzi, w budynku %d", getpid(), bank->w_budynku);
    zapisz_log(tekst);
    podnies(SEM_PAMIEC);

    return 0;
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
    int dzien;
    char tekst[100];

    srand(time(NULL) + getpid());
    stanowisko = wylosuj_stanowisko();

    bank = dolacz_ipc();
    // o godzine dluzej niz bank jest czynny, wiec czesc klientow przyjdzie po zamknieciu
    dzien = (bank->par.Tk - bank->par.Tp + 1) * SEKUND_NA_GODZINE;
    sleep(rand() % dzien);

    sprintf(tekst, "Klient %d: przychodzi, cel: %s", getpid(), nazwy[stanowisko]);
    zapisz_log(tekst);

    if (wejdz_do_banku(bank) == -1) {
        odlacz_pamiec(bank);
        return 0;
    }

    nr_biletu = pobierz_bilet(stanowisko);
    if (nr_biletu != 0) {
        sprintf(tekst, "Klient %d: ma bilet %s nr %d", getpid(), nazwy[stanowisko], nr_biletu);
        zapisz_log(tekst);
        czekaj_na_obsluge();
    }
    wyjdz_z_banku(bank);

    odlacz_pamiec(bank);
    return 0;
}
