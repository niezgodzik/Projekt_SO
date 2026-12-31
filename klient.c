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

// staje w krotszej kolejce, a gdy czeka wiecej niz K osob, wlacza drugi automat
int wybierz_automat(struct stan_banku *bank)
{
    int nr = 0;
    int czeka;
    char tekst[100];

    opusc(SEM_PAMIEC);
    if (!bank->automat_czynny[0] ||
        (bank->automat_czynny[1] && bank->kolejka_automatu[1] < bank->kolejka_automatu[0]))
        nr = 1;
    bank->kolejka_automatu[nr]++;
    sprintf(tekst, "Klient %d: staje w kolejce do biletomatu %d, osob w kolejce %d",
            getpid(), nr + 1, bank->kolejka_automatu[nr]);
    zapisz_log(tekst);

    czeka = bank->kolejka_automatu[0] + bank->kolejka_automatu[1];
    if (czeka > bank->par.K && !bank->automat_czynny[1 - nr]) {
        bank->automat_czynny[1 - nr] = 1;
        sprintf(tekst, "Biletomat %d: wlacza sie, po bilet czeka %d osob", 2 - nr, czeka);
        zapisz_log(tekst);
    }
    podnies(SEM_PAMIEC);

    return nr;
}

int pobierz_bilet(struct stan_banku *bank, int stanowisko)
{
    struct komunikat kom;

    kom.mtype = TYP_AUTOMATU + wybierz_automat(bank);
    kom.pid_klienta = getpid();
    kom.stanowisko = stanowisko;
    kom.nr_biletu = 0;
    kom.urzednik = -1;
    wyslij(KOL_PROSBY, &kom);
    odbierz(KOL_ODPOWIEDZI, getpid(), &kom);

    return kom.nr_biletu;
}

void wroc_do_urzednika(struct komunikat *kom)
{
    char tekst[100];

    sprintf(tekst, "Klient %d: po oplacie wraca do %s", getpid(), nazwy[kom->urzednik]);
    zapisz_log(tekst);
    kom->stanowisko = kom->urzednik;
    kom->mtype = TYP_BEZ_KOLEJKI;
    wyslij(KOL_STANOWISKA + kom->stanowisko, kom);
}

// pracownik odsyla nr_biletu 0, gdy sprawa jest zalatwiona, a inny numer to skierowanie
void czekaj_na_obsluge(void)
{
    struct komunikat kom;
    char tekst[100];

    odbierz(KOL_ODPOWIEDZI, getpid(), &kom);
    while (kom.nr_biletu != 0 || (kom.stanowisko == KASA && kom.urzednik != -1)) {
        if (kom.nr_biletu != 0) {
            sprintf(tekst, "Klient %d: idzie ze skierowaniem do %s, bilet nr %d",
                    getpid(), nazwy[kom.stanowisko], kom.nr_biletu);
            zapisz_log(tekst);
        } else {
            wroc_do_urzednika(&kom);
        }
        odbierz(KOL_ODPOWIEDZI, getpid(), &kom);
    }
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

    nr_biletu = pobierz_bilet(bank, stanowisko);
    if (nr_biletu != 0) {
        sprintf(tekst, "Klient %d: ma bilet %s nr %d", getpid(), nazwy[stanowisko], nr_biletu);
        zapisz_log(tekst);
        czekaj_na_obsluge();
    }
    wyjdz_z_banku(bank);

    odlacz_pamiec(bank);
    return 0;
}
