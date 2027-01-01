// Zapis do plikow: przebieg symulacji i raport dzienny

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>

#include "logi.h"

#define PLIK_LOGOW "logi.txt"
#define PLIK_RAPORTU "raport.txt"

char *nazwy[ILE_STANOWISK] = {"DKI", "DKB", "EKH", "DKZ", "KASA"};

int utworz_plik(char *nazwa)
{
    int plik;

    plik = open(nazwa, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (plik == -1) {
        perror(nazwa);
        return -1;
    }
    if (close(plik) == -1)
        perror("close");
    return 0;
}

int utworz_logi(void)
{
    if (utworz_plik(PLIK_LOGOW) == -1 || utworz_plik(PLIK_RAPORTU) == -1)
        return -1;
    return 0;
}

// caly wiersz idzie jednym write z O_APPEND, zeby wpisy procesow sie nie mieszaly
void dopisz_do_pliku(char *nazwa, char *wiersz)
{
    int plik;

    plik = open(nazwa, O_WRONLY | O_APPEND);
    if (plik == -1) {
        perror(nazwa);
        return;
    }
    if (write(plik, wiersz, strlen(wiersz)) == -1)
        perror(nazwa);
    if (close(plik) == -1)
        perror("close");
}

void zapisz_log(char *tekst)
{
    char godzina[10];
    char wiersz[200];
    time_t teraz;

    teraz = time(NULL);
    strftime(godzina, sizeof(godzina), "%H:%M:%S", localtime(&teraz));
    snprintf(wiersz, sizeof(wiersz), "[%s] %s\n", godzina, tekst);

    if (write(1, wiersz, strlen(wiersz)) == -1)
        perror("write");

    dopisz_do_pliku(PLIK_LOGOW, wiersz);
}

void zapisz_raport(struct komunikat *kom)
{
    char wiersz[200];

    sprintf(wiersz, "%d - skierowanie do %s - wystawil %s\n", kom->pid_klienta,
            nazwy[kom->stanowisko], kom->wystawil == -1 ? "Biletomat" : nazwy[kom->wystawil]);
    dopisz_do_pliku(PLIK_RAPORTU, wiersz);
}
