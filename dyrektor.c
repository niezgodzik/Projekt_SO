// Dyrektor - program glowny, uruchamia i konczy symulacje

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"
#include "bledy.h"

#define MAX_N 500         // gorna granica dla N, kolejka miesci 512 komunikatow
#define MAX_LIMIT 1000    // gorna granica dla limitow L1, L2, L3

#define ILE_AUTOMATOW 2
#define ILE_PRACOWNIKOW 6
#define ILE_KLIENTOW 50
#define PIERWSZY_KLIENT (ILE_AUTOMATOW + ILE_PRACOWNIKOW)
#define ILE_PROCESOW (PIERWSZY_KLIENT + ILE_KLIENTOW)

struct stan_banku *bank;
pid_t procesy[ILE_PROCESOW];
volatile sig_atomic_t ile_procesow = 0;
volatile sig_atomic_t przerwano = 0;
volatile sig_atomic_t ewakuacja = 0;

void uzycie_i_koniec(void)
{
    fprintf(stderr, "Uzycie: ./dyrektor N K L1 L2 L3 Tp Tk\n");
    fprintf(stderr, "Przyklad: ./dyrektor 20 10 5 5 5 8 16\n");
    exit(1);
}

// zamienia napis na liczbe calkowita
// zwraca 0 gdy sie udalo, -1 gdy napis nie jest liczba
int zamien_na_liczbe(char *napis, int *wynik)
{
    char *koniec;
    long liczba;

    errno = 0;
    liczba = strtol(napis, &koniec, 10);

    if (errno != 0 || koniec == napis || *koniec != '\0')
        return -1;
    if (liczba < INT_MIN || liczba > INT_MAX)
        return -1;

    *wynik = (int)liczba;
    return 0;
}

void wczytaj_parametry(int argc, char *argv[], struct parametry *p)
{
    int wartosci[7];
    int i;

    if (argc != 8) {
        fprintf(stderr, "Blad: podano %d parametrow, a potrzeba 7\n", argc - 1);
        uzycie_i_koniec();
    }

    for (i = 0; i < 7; i++) {
        if (zamien_na_liczbe(argv[i + 1], &wartosci[i]) == -1) {
            fprintf(stderr, "Blad: parametr nr %d (\"%s\") nie jest liczba calkowita\n",
                    i + 1, argv[i + 1]);
            uzycie_i_koniec();
        }
    }

    p->N = wartosci[0];
    p->K = wartosci[1];
    p->L1 = wartosci[2];
    p->L2 = wartosci[3];
    p->L3 = wartosci[4];
    p->Tp = wartosci[5];
    p->Tk = wartosci[6];

    if (p->N < 2 || p->N > MAX_N) {
        fprintf(stderr, "Blad: N musi byc z zakresu 2-%d\n", MAX_N);
        uzycie_i_koniec();
    }

    if (2 * p->K < p->N || p->K >= p->N) {
        fprintf(stderr, "Blad: K musi byc z zakresu %d-%d (N/2 <= K < N)\n", (p->N + 1) / 2, p->N - 1);
        uzycie_i_koniec();
    }
    if (p->L1 < 0 || p->L1 > MAX_LIMIT || p->L2 < 0 || p->L2 > MAX_LIMIT ||
        p->L3 < 0 || p->L3 > MAX_LIMIT) {
        fprintf(stderr, "Blad: limity L1, L2, L3 musza byc z zakresu 0-%d\n", MAX_LIMIT);
        uzycie_i_koniec();
    }
    if (p->Tp < 0 || p->Tp > 23) {
        fprintf(stderr, "Blad: Tp musi byc godzina z zakresu 0-23\n");
        uzycie_i_koniec();
    }
    if (p->Tk <= p->Tp || p->Tk > 24) {
        fprintf(stderr, "Blad: Tk musi byc pozniej niz Tp i nie pozniej niz 24\n");
        uzycie_i_koniec();
    }
}

void ustaw_stan_poczatkowy(struct parametry par)
{
    int i;

    bank->par = par;
    bank->zamkniecie = time(NULL) + (par.Tk - par.Tp) * SEKUND_NA_GODZINE;
    bank->zostalo[DKI] = -1;
    bank->zostalo[DKB] = par.L1;
    bank->zostalo[DKZ] = par.L2;
    bank->zostalo[EKH] = par.L3;
    bank->zostalo[KASA] = -1;
    for (i = 0; i < ILE_STANOWISK; i++)
        bank->pracuje[i] = 1;
    bank->pracuje[KASA] = 2;
    bank->w_budynku = 0;
    bank->kolejka_automatu[0] = 0;
    bank->kolejka_automatu[1] = 0;
    bank->automat_czynny[0] = 1;
    bank->automat_czynny[1] = 0;
    for (i = 0; i < ILE_STANOWISK; i++)
        bank->ostatni_bilet[i] = 0;
}

void zatrzymaj_procesy(void)
{
    int i;

    for (i = 0; i < ile_procesow; i++) {
        if (procesy[i] != 0 && kill(procesy[i], SIGTERM) == -1 && errno != ESRCH)
            perror("kill");
    }
}

void obsluga_sigint(int sig)
{
    int stary_errno = errno;

    (void)sig;
    przerwano = 1;
    zatrzymaj_procesy();
    errno = stary_errno;
}

// sygnal 1: dyrektor kaze skonczyc prace jednemu z pracownikow
void obsluga_sigusr1(int sig)
{
    int stary_errno = errno;
    int pierwszy = time(NULL) % ILE_PRACOWNIKOW;
    int i;
    int nr;

    (void)sig;
    for (i = 0; i < ILE_PRACOWNIKOW; i++) {
        nr = ILE_AUTOMATOW + (pierwszy + i) % ILE_PRACOWNIKOW;
        if (procesy[nr] != 0) {
            if (kill(procesy[nr], SIGUSR1) == -1)
                perror("kill");
            break;
        }
    }
    errno = stary_errno;
}

// sygnal 2: bank od razu sie zamyka, a wszyscy klienci wychodza
void obsluga_sigusr2(int sig)
{
    int stary_errno = errno;
    int i;

    (void)sig;
    ewakuacja = 1;
    if (bank != NULL)
        bank->zamkniecie = time(NULL);
    for (i = PIERWSZY_KLIENT; i < ile_procesow; i++) {
        if (procesy[i] != 0 && kill(procesy[i], SIGUSR2) == -1)
            perror("kill");
    }
    errno = stary_errno;
}

void ustaw_sygnaly(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = obsluga_sigint;
    if (sigaction(SIGINT, &sa, NULL) == -1)
        blad_systemowy("sigaction");
    sa.sa_handler = obsluga_sigusr1;
    if (sigaction(SIGUSR1, &sa, NULL) == -1)
        blad_systemowy("sigaction");
    sa.sa_handler = obsluga_sigusr2;
    if (sigaction(SIGUSR2, &sa, NULL) == -1)
        blad_systemowy("sigaction");
}

int ilu_klientow(void)
{
    int i;
    int ilu = 0;

    for (i = PIERWSZY_KLIENT; i < ile_procesow; i++) {
        if (procesy[i] != 0)
            ilu++;
    }
    return ilu;
}

void czekaj_do_zamkniecia(void)
{
    time_t teraz = time(NULL);

    // sygnal przerywa sleep, wiec trzeba sprawdzic, czy to juz pora
    while (!przerwano && teraz < bank->zamkniecie) {
        sleep(bank->zamkniecie - teraz);
        teraz = time(NULL);
    }
    if (!przerwano)
        zapisz_log("Dyrektor: bank zamkniety, pracownicy koncza prace");
}

void czekaj_na_procesy(void)
{
    pid_t pid;
    int status;
    int nr;
    char tekst[100];

    while (1) {
        pid = wait(&status);
        if (pid == -1) {
            if (errno == EINTR)
                continue;
            if (errno != ECHILD)
                perror("wait");
            break;
        }

        nr = 0;
        while (procesy[nr] != pid)
            nr++;
        procesy[nr] = 0;

        if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
            sprintf(tekst, "Dyrektor: proces %d zakonczyl sie z kodem %d", pid, WEXITSTATUS(status));
            zapisz_log(tekst);
        }
        // bez biletomatu lub pracownika klienci czekaliby bez konca
        if (status != 0 && nr < PIERWSZY_KLIENT)
            zatrzymaj_procesy();
        if (nr >= PIERWSZY_KLIENT && ilu_klientow() == 0) {
            if (status == 0 && !przerwano)
                czekaj_do_zamkniecia();
            zatrzymaj_procesy();
        }
    }
}

void uruchom(char *program, char *argument)
{
    pid_t pid;

    pid = fork();
    switch (pid) {
        case -1:
            perror("fork");
            zatrzymaj_procesy();
            czekaj_na_procesy();
            usun_ipc();
            exit(1);
        case 0:
            execl(program, program, argument, NULL);
            perror(program);
            exit(1);
        default:
            procesy[ile_procesow] = pid;
            ile_procesow++;
            // Ctrl+C moglo przyjsc, zanim PID trafil do tablicy
            if (przerwano && kill(pid, SIGTERM) == -1)
                perror("kill");
    }
}

void uruchom_procesy(void)
{
    int stanowiska[ILE_PRACOWNIKOW] = {DKI, DKB, EKH, DKZ, KASA, KASA};
    char argument[12];
    int i;

    for (i = 0; i < ILE_AUTOMATOW && !przerwano; i++) {
        sprintf(argument, "%d", i);
        uruchom("./biletomat", argument);
    }
    for (i = 0; i < ILE_PRACOWNIKOW && !przerwano; i++) {
        sprintf(argument, "%d", stanowiska[i]);
        uruchom("./pracownik", argument);
    }
    for (i = 0; i < ILE_KLIENTOW && !przerwano && !ewakuacja; i++)
        uruchom("./klient", NULL);
}

int main(int argc, char *argv[])
{
    struct parametry par;
    char tekst[100];

    wczytaj_parametry(argc, argv, &par);

    ustaw_sygnaly();
    utworz_semafory(par.N);
    bank = utworz_pamiec();
    ustaw_stan_poczatkowy(par);
    utworz_kolejki();

    if (utworz_logi() == -1) {
        odlacz_pamiec(bank);
        usun_ipc();
        exit(1);
    }
    sprintf(tekst, "Dyrektor %d: N=%d K=%d L1=%d L2=%d L3=%d, bank czynny %d-%d",
            getpid(), par.N, par.K, par.L1, par.L2, par.L3, par.Tp, par.Tk);
    zapisz_log(tekst);
    zapisz_log("Dyrektor: struktury IPC utworzone");

    uruchom_procesy();
    if (ilu_klientow() == 0)
        zatrzymaj_procesy();
    czekaj_na_procesy();
    if (ewakuacja)
        zapisz_log("Dyrektor: po sygnale 2 klienci opuscili bank");
    if (przerwano)
        zapisz_log("Dyrektor: symulacja przerwana");

    odlacz_pamiec(bank);
    usun_ipc();
    zapisz_log("Dyrektor: struktury IPC usuniete");

    return 0;
}
