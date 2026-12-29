// Zapis do plikow: przebieg symulacji i raport dzienny

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>

#include "logi.h"

#define PLIK_LOGOW "logi.txt"

char *nazwy[ILE_STANOWISK] = {"DKI", "DKB", "EKH", "DKZ", "KASA"};

int utworz_logi(void)
{
    int plik;

    plik = open(PLIK_LOGOW, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (plik == -1) {
        perror("open " PLIK_LOGOW);
        return -1;
    }
    if (close(plik) == -1)
        perror("close");
    return 0;
}

// caly wiersz idzie jednym write z O_APPEND, zeby wpisy procesow sie nie mieszaly
void zapisz_log(char *tekst)
{
    char godzina[10];
    char wiersz[200];
    time_t teraz;
    int plik;

    teraz = time(NULL);
    strftime(godzina, sizeof(godzina), "%H:%M:%S", localtime(&teraz));
    snprintf(wiersz, sizeof(wiersz), "[%s] %s\n", godzina, tekst);

    if (write(1, wiersz, strlen(wiersz)) == -1)
        perror("write");

    plik = open(PLIK_LOGOW, O_WRONLY | O_APPEND);
    if (plik == -1) {
        perror("open " PLIK_LOGOW);
        return;
    }
    if (write(plik, wiersz, strlen(wiersz)) == -1)
        perror("write " PLIK_LOGOW);
    if (close(plik) == -1)
        perror("close");
}
