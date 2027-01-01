// Klient - przychodzi do banku, pobiera bilet i zalatwia sprawe

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

#define PROMIL_VIP 5

struct stan_banku *bank;
int stanowisko;
int vip;

// zwraca 0 gdy klient wszedl, -1 gdy go nie wpuszczono
int wejdz_do_banku(int wiek, int ile_osob)
{
    char tekst[100];
    char *powod = NULL;

    zmien_semafor(SEM_WEJSCIE, -ile_osob);

    opusc(SEM_PAMIEC);
    if (wiek < 16)
        powod = "ma mniej niz 16 lat";
    else if (time(NULL) >= bank->zamkniecie)
        powod = "bank zamkniety";
    else if (bank->zostalo[DKB] == 0 && bank->zostalo[DKZ] == 0 && bank->zostalo[EKH] == 0)
        powod = "limity urzednikow wyczerpane";

    if (powod != NULL) {
        sprintf(tekst, "Klient %d: nie wpuszczony, %s", getpid(), powod);
        zapisz_log(tekst);
        podnies(SEM_PAMIEC);
        zmien_semafor(SEM_WEJSCIE, ile_osob);
        return -1;
    }
    bank->w_budynku += ile_osob;
    sprintf(tekst, "Klient %d: wchodzi, w budynku %d", getpid(), bank->w_budynku);
    zapisz_log(tekst);
    podnies(SEM_PAMIEC);

    return 0;
}

void wyjdz_z_banku(int ile_osob)
{
    char tekst[100];

    opusc(SEM_PAMIEC);
    bank->w_budynku -= ile_osob;
    sprintf(tekst, "Klient %d: wychodzi, w budynku %d", getpid(), bank->w_budynku);
    zapisz_log(tekst);
    podnies(SEM_PAMIEC);

    zmien_semafor(SEM_WEJSCIE, ile_osob);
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
int wybierz_automat(void)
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

int pobierz_bilet(void)
{
    struct komunikat kom;

    kom.mtype = TYP_AUTOMATU + wybierz_automat();
    kom.pid_klienta = getpid();
    kom.stanowisko = stanowisko;
    kom.nr_biletu = 0;
    kom.urzednik = -1;
    kom.wystawil = -1;
    kom.vip = vip;
    wyslij(KOL_PROSBY, &kom);
    odbierz(KOL_ODPOWIEDZI, getpid(), &kom);

    return kom.nr_biletu;
}

// zwraca 0 gdy klient czeka na urzednika, -1 gdy urzednik skonczyl juz prace
int wroc_do_urzednika(struct komunikat *kom)
{
    char tekst[100];
    int wynik = 0;

    kom->stanowisko = kom->urzednik;
    opusc(SEM_PAMIEC);
    if (bank->pracuje[kom->stanowisko] > 0) {
        sprintf(tekst, "Klient %d: po oplacie wraca do %s", getpid(), nazwy[kom->stanowisko]);
        kom->mtype = TYP_BEZ_KOLEJKI;
        wyslij(KOL_STANOWISKA + kom->stanowisko, kom);
    } else {
        sprintf(tekst, "Klient %d: po oplacie nie zastal juz %s, wpis do raportu",
                getpid(), nazwy[kom->stanowisko]);
        zapisz_raport(kom);
        wynik = -1;
    }
    zapisz_log(tekst);
    podnies(SEM_PAMIEC);

    return wynik;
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
        } else if (wroc_do_urzednika(&kom) == -1) {
            return;
        }
        odbierz(KOL_ODPOWIEDZI, getpid(), &kom);
    }
}

void zalatw_sprawe(void)
{
    int nr_biletu;
    char tekst[100];

    nr_biletu = pobierz_bilet();
    if (nr_biletu != 0) {
        sprintf(tekst, "Klient %d: ma bilet %s nr %d", getpid(), nazwy[stanowisko], nr_biletu);
        zapisz_log(tekst);
        czekaj_na_obsluge();
    }
}

void *opiekun(void *arg)
{
    char tekst[100];

    (void)arg;
    sprintf(tekst, "Opiekun klienta %d: zalatwia sprawe razem z dzieckiem", getpid());
    zapisz_log(tekst);
    zalatw_sprawe();
    return NULL;
}

void zalatw_z_opiekunem(void)
{
    pthread_t watek;

    // funkcje pthread nie ustawiaja errno, tylko zwracaja kod bledu
    errno = pthread_create(&watek, NULL, opiekun, NULL);
    if (errno != 0) {
        perror("pthread_create");
        return;
    }
    errno = pthread_join(watek, NULL);
    if (errno != 0)
        perror("pthread_join");
}

int main()
{
    int wiek;
    int ile_osob;
    int dzien;
    char tekst[100];

    srand(time(NULL) + getpid());
    stanowisko = wylosuj_stanowisko();
    vip = rand() % 1000 < PROMIL_VIP;
    wiek = 14 + rand() % 60;
    ile_osob = wiek < 18 ? 2 : 1;    // dziecko przychodzi z opiekunem

    bank = dolacz_ipc();
    // o godzine dluzej niz bank jest czynny, wiec czesc klientow przyjdzie po zamknieciu
    dzien = (bank->par.Tk - bank->par.Tp + 1) * SEKUND_NA_GODZINE;
    sleep(rand() % dzien);

    sprintf(tekst, "Klient %d: przychodzi, cel: %s, wiek %d%s%s", getpid(), nazwy[stanowisko],
            wiek, wiek < 18 ? " (z opiekunem)" : "", vip ? ", VIP" : "");
    zapisz_log(tekst);

    if (wejdz_do_banku(wiek, ile_osob) == 0) {
        if (wiek < 18)
            zalatw_z_opiekunem();
        else
            zalatw_sprawe();
        wyjdz_z_banku(ile_osob);
    }

    odlacz_pamiec(bank);
    return 0;
}
