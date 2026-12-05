#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <stdbool.h>

/* ==================== CONSTANTES & TYPES ==================== */

#define VERT  "\033[1;32m"
#define JAUNE "\033[1;33m"
#define ROUGE "\033[1;31m"
#define RESET "\033[0m"

#define FICHIER_SCORES "scores.txt"
#define MAX_SCORES     10
#define MAX_ENTREES    1000
#define MAX_NOM        30
#define MAX_TAB        8

#define PTS_ROBOT            50
#define PTS_COMPTE           40
#define PTS_MASTER_FACILE    20
#define PTS_MASTER_MOYEN     30
#define PTS_MASTER_DIFFICILE 40
#define PTS_TRI              20

typedef struct
{
    char nom[MAX_NOM];
    char jeu[20];
    int score;
} Score;

typedef struct
{
    char nom[MAX_NOM];
    int total;
} Total;

typedef struct
{
    const char *nom;
    int nbLignes;
    const char *lab[15];
    const char *courte;
    const char *longue;
} RobotLevel;

typedef struct
{
    int comparisons;
    int swaps;
} Stats;

typedef struct
{
    const char *name;
    int sorted[MAX_TAB];
    Stats stats;
    int total;
} TriResult;

/* ==================== PROTOTYPES ==================== */

/* Helpers */
bool lireLigne(char *buf, size_t size);
bool lireEntier(const char *prompt, int *out);
int calculerScore(int base, int penalite, int nbEchecs, int minimum);
bool loginJoueur(char *nom, size_t taille);

/* Scores & Classements */
int chargerScores(Score t[]);
void sauvegarderScore(const char *nom, const char *jeu, int score);
int meilleursScores(const Score all[], int n, Score best[]);
int comparerScores(const void *a, const void *b);
int comparerTotaux(const void *a, const void *b);
void afficherClassementJeu(const char *jeu);
void afficherClassementGlobal(void);
void finishGame(const char *nom, const char *jeu, int score);
void menuClassement(void);

/* 1. Le Compte est Bon */
int Operation(int x, int y, char o, bool *divZero);
int BonCompte(void);

/* 2. Mastermind */
int jouerMastermind(int nombreSecret, int base);
int Mastermind(void);

/* 3. Course de Robots */
void afficherLab(const RobotLevel *lvl);
int jouerRobot(const RobotLevel *lvl);
int CourseRobot(void);

/* 4. Tri Ultime */
void afficherTab(const int tab[], int n);
void copierTableau(const int source[], int dest[], int n);
void genererTableau(int tab[], int *n);
void swapInt(int *a, int *b);
int min3(int a, int b, int c);
void BubbleSort(int tab[], int n, Stats *s);
void SelectionSort(int tab[], int n, Stats *s);
void InsertionSort(int tab[], int n, Stats *s);
void afficherPerf(const TriResult *r, int n);
int menuTri(const int tab[], int n);
int TriUltime(void);

/* ==================== HELPERS ==================== */

bool lireLigne(char *buf, size_t size)
{
    if (fgets(buf, (int)size, stdin) == NULL)
        return false;

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n')
    {
        buf[len - 1] = '\0';
        if (len > 1 && buf[len - 2] == '\r')
            buf[len - 2] = '\0';
    }
    else
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
    return true;
}

bool lireEntier(const char *prompt, int *out)
{
    char buf[64];
    if (prompt != NULL)
        printf("%s", prompt);
    if (!lireLigne(buf, sizeof(buf)))
        return false;

    char *start = buf;
    while (isspace((unsigned char)*start))
        start++;
    if (*start == '\0')
        return false;

    char *end = NULL;
    long val = strtol(start, &end, 10);
    while (*end != '\0' && isspace((unsigned char)*end))
        end++;
    if (*end != '\0')
        return false;

    *out = (int)val;
    return true;
}

int calculerScore(int base, int penalite, int nbEchecs, int minimum)
{
    int s = base - penalite * nbEchecs;
    return (s < minimum) ? minimum : s;
}

bool loginJoueur(char *nom, size_t taille)
{
    char buf[128];
    while (1)
    {
        printf("\n========== Mini-Jeux Algorithmiques ==========\n");
        printf("Entrez votre nom (sans espaces, ou '0' pour quitter) : ");
        if (!lireLigne(buf, sizeof(buf)))
            return false;

        if (strcmp(buf, "0") == 0)
            return false;

        size_t len = strlen(buf);
        bool valide = (len > 0 && len < taille);
        for (size_t i = 0; i < len && valide; i++)
        {
            if (isspace((unsigned char)buf[i]))
                valide = false;
        }

        if (!valide)
        {
            printf("%sVeuillez entrer un nom valide sans espaces.%s\n", ROUGE, RESET);
            continue;
        }

        strcpy(nom, buf);
        return true;
    }
}

/* ==================== SCORES & CLASSEMENTS ==================== */

int chargerScores(Score t[])
{
    FILE *f = fopen(FICHIER_SCORES, "r");
    if (f == NULL)
        return 0;

    int n = 0;
    while (n < MAX_ENTREES &&
           fscanf(f, "%29s %19s %d", t[n].nom, t[n].jeu, &t[n].score) == 3)
    {
        n++;
    }
    fclose(f);
    return n;
}

void sauvegarderScore(const char *nom, const char *jeu, int score)
{
    FILE *f = fopen(FICHIER_SCORES, "a");
    if (f == NULL)
    {
        printf("%sErreur : impossible d'ecrire dans %s%s\n", ROUGE, FICHIER_SCORES, RESET);
        return;
    }
    fprintf(f, "%s %s %d\n", nom, jeu, score);
    fclose(f);
}

int meilleursScores(const Score all[], int n, Score best[])
{
    int m = 0;
    for (int i = 0; i < n; i++)
    {
        int trouve = -1;
        for (int j = 0; j < m; j++)
        {
            if (strcmp(best[j].nom, all[i].nom) == 0 &&
                strcmp(best[j].jeu, all[i].jeu) == 0)
            {
                trouve = j;
                break;
            }
        }
        if (trouve < 0)
            best[m++] = all[i];
        else if (all[i].score > best[trouve].score)
            best[trouve].score = all[i].score;
    }
    return m;
}

int comparerScores(const void *a, const void *b)
{
    const Score *sa = (const Score *)a;
    const Score *sb = (const Score *)b;
    return (sb->score > sa->score) - (sb->score < sa->score);
}

int comparerTotaux(const void *a, const void *b)
{
    const Total *ta = (const Total *)a;
    const Total *tb = (const Total *)b;
    return (tb->total > ta->total) - (tb->total < ta->total);
}

void afficherClassementJeu(const char *jeu)
{
    static Score all[MAX_ENTREES], best[MAX_ENTREES], sel[MAX_ENTREES];
    int n = chargerScores(all);
    int m = meilleursScores(all, n, best);

    int k = 0;
    for (int i = 0; i < m; i++)
    {
        if (strcmp(best[i].jeu, jeu) == 0)
            sel[k++] = best[i];
    }
    qsort(sel, (size_t)k, sizeof(Score), comparerScores);

    printf("\n======== CLASSEMENT : %s ========\n", jeu);
    if (k == 0)
    {
        printf("Aucun score pour ce jeu.\n");
    }
    else
    {
        printf("%-4s %-18s %s\n", "Rang", "Joueur", "Meilleur score");
        printf("---------------------------------------\n");
        for (int i = 0; i < k && i < MAX_SCORES; i++)
            printf("%-4d %-18s %d\n", i + 1, sel[i].nom, sel[i].score);
    }
    printf("=======================================\n");
}

void afficherClassementGlobal(void)
{
    static Score all[MAX_ENTREES], best[MAX_ENTREES];
    static Total tot[MAX_ENTREES];
    int n = chargerScores(all);
    int m = meilleursScores(all, n, best);

    int nt = 0;
    for (int i = 0; i < m; i++)
    {
        int trouve = -1;
        for (int j = 0; j < nt; j++)
        {
            if (strcmp(tot[j].nom, best[i].nom) == 0)
            {
                trouve = j;
                break;
            }
        }
        if (trouve < 0)
        {
            strcpy(tot[nt].nom, best[i].nom);
            tot[nt].total = best[i].score;
            nt++;
        }
        else
        {
            tot[trouve].total += best[i].score;
        }
    }
    qsort(tot, (size_t)nt, sizeof(Total), comparerTotaux);

    printf("\n======== CLASSEMENT GLOBAL ========\n");
    if (nt == 0)
    {
        printf("Aucun score enregistre.\n");
    }
    else
    {
        printf("%-4s %-18s %s\n", "Rang", "Joueur", "Total");
        printf("---------------------------------------\n");
        for (int i = 0; i < nt && i < MAX_SCORES; i++)
            printf("%-4d %-18s %d\n", i + 1, tot[i].nom, tot[i].total);
    }
    printf("===================================\n");
}

void finishGame(const char *nom, const char *jeu, int score)
{
    sauvegarderScore(nom, jeu, score);
    printf("\n%s>>> Score obtenu : %d points%s\n", VERT, score, RESET);
    afficherClassementJeu(jeu);
    afficherClassementGlobal();
}

void menuClassement(void)
{
    afficherClassementGlobal();

    while (1)
    {
        int choix = -1;
        printf("\n--- Classements ---\n"
               "[1] Le Compte est Bon\n"
               "[2] Mastermind\n"
               "[3] Course de Robots\n"
               "[4] Tri Ultime\n"
               "[5] Classement global\n"
               "[0] Retour\n");

        if (!lireEntier("Quel classement afficher ? ", &choix))
            continue;

        switch (choix)
        {
        case 1:
            afficherClassementJeu("Compte");
            break;
        case 2:
            afficherClassementJeu("Mastermind");
            break;
        case 3:
            afficherClassementJeu("Robot");
            break;
        case 4:
            afficherClassementJeu("Tri");
            break;
        case 5:
            afficherClassementGlobal();
            break;
        case 0:
            return;
        default:
            printf("%sChoix invalide.%s\n", ROUGE, RESET);
            break;
        }
    }
}

/* ==================== 1. LE COMPTE EST BON ==================== */

int Operation(int x, int y, char o, bool *divZero)
{
    *divZero = false;
    switch (o)
    {
    case '+':
        return x + y;
    case '-':
        return x - y;
    case '*':
        return x * y;
    case '/':
        if (y == 0)
        {
            *divZero = true;
            return 0;
        }
        return x / y;
    default:
        return 0;
    }
}

int BonCompte(void)
{
    int nums[6];
    int target;
    int tentatives = 0;
    const char labels[6] = {'a', 'b', 'c', 'd', 'e', 'f'};

    printf("\n=== Le Compte est Bon ===\n");
    printf("Entrez 6 nombres et un nombre cible :\n");

    for (int i = 0; i < 6; i++)
    {
        char prompt[16];
        snprintf(prompt, sizeof(prompt), "%c = ", labels[i]);
        while (!lireEntier(prompt, &nums[i]))
            printf("%sVeuillez entrer un nombre valide.%s\n", ROUGE, RESET);
    }

    while (!lireEntier("Target number = ", &target))
        printf("%sVeuillez entrer un nombre valide.%s\n", ROUGE, RESET);

    while (1)
    {
        printf("\nUse these numbers: [");
        for (int i = 0; i < 6; i++)
        {
            printf("%d", nums[i]);
            if (i < 5)
                printf(", ");
        }
        printf("] | Target: %d\n", target);

        int result = 0;
        while (!lireEntier("Your first number: ", &result))
            printf("%sEntrez un premier nombre valide.%s\n", ROUGE, RESET);

        printf("Depart : %d\n", result);

        for (int i = 1; i < 6; i++)
        {
            char op = '\0';
            char buf[32];
            while (1)
            {
                printf("Etape %d - Operation (+, -, *, /): ", i);
                if (!lireLigne(buf, sizeof(buf)))
                    return -1;
                if (strlen(buf) == 1 &&
                    (buf[0] == '+' || buf[0] == '-' || buf[0] == '*' || buf[0] == '/'))
                {
                    op = buf[0];
                    break;
                }
                printf("%sOperation invalide. Utilisez +, -, * ou /.%s\n", ROUGE, RESET);
            }

            int next = 0;
            while (!lireEntier("Next number: ", &next))
                printf("%sVeuillez entrer un nombre valide.%s\n", ROUGE, RESET);

            bool divZero = false;
            result = Operation(result, next, op, &divZero);
            if (divZero)
                printf("%sError: Division by zero! => 0%s\n", ROUGE, RESET);
            else
                printf("%c %d => %d\n", op, next, result);
        }

        tentatives++;
        printf("Result: %d\n", result);

        if (result == target)
        {
            printf("%sLe Compte est Bon !%s\n", VERT, RESET);
            return calculerScore(PTS_COMPTE, 5, tentatives - 1, 5);
        }

        printf("%sTry again!%s\n", ROUGE, RESET);
        int retry = 1;
        while (!lireEntier("Reessayer ? (1 = Oui, 0 = Abandonner) : ", &retry) ||
               (retry != 0 && retry != 1))
            ;
        if (retry == 0)
            return -1;
    }
}

/* ==================== 2. MASTERMIND ==================== */

int jouerMastermind(int nombreSecret, int base)
{
    int n = 0;
    int temp = nombreSecret;
    while (temp > 0)
    {
        n++;
        temp /= 10;
    }

    int secret[10];
    for (int i = n - 1; i >= 0; i--)
    {
        secret[i] = nombreSecret % 10;
        nombreSecret /= 10;
    }

    int essai[10];
    char saisie[100];
    int nbEssais = 0;

    printf("\nLe nombre secret a %d chiffres.\n", n);
    printf("%sVert%s  : bon chiffre, bonne place | ", VERT, RESET);
    printf("%sJaune%s : autre place | ", JAUNE, RESET);
    printf("%sRouge%s : absent (q pour abandonner)\n", ROUGE, RESET);

    while (1)
    {
        printf("Essai %d : ", nbEssais + 1);
        if (!lireLigne(saisie, sizeof(saisie)))
            return -1;

        if (strcmp(saisie, "q") == 0 || strcmp(saisie, "Q") == 0)
            return -1;

        bool valide = ((int)strlen(saisie) == n);
        for (int i = 0; saisie[i] != '\0' && valide; i++)
        {
            if (!isdigit((unsigned char)saisie[i]))
                valide = false;
        }

        if (!valide)
        {
            printf("%sEntrez exactement %d chiffres.%s\n", ROUGE, n, RESET);
            continue;
        }

        nbEssais++;

        for (int i = 0; i < n; i++)
            essai[i] = saisie[i] - '0';

        int couleur[10] = {0};
        bool utilise[10] = {false};
        int nbVerts = 0;

        for (int i = 0; i < n; i++)
        {
            if (essai[i] == secret[i])
            {
                couleur[i] = 2;
                utilise[i] = true;
                nbVerts++;
            }
        }

        for (int i = 0; i < n; i++)
        {
            if (couleur[i] != 2)
            {
                for (int j = 0; j < n; j++)
                {
                    if (!utilise[j] && secret[j] == essai[i])
                    {
                        couleur[i] = 1;
                        utilise[j] = true;
                        break;
                    }
                }
            }
        }

        printf("          ");
        for (int i = 0; i < n; i++)
        {
            const char *c = (couleur[i] == 2) ? VERT : (couleur[i] == 1) ? JAUNE : ROUGE;
            printf("%s%d%s ", c, essai[i], RESET);
        }
        printf("\n");

        if (nbVerts == n)
        {
            printf("\n%sBravo ! Vous avez trouve en %d essais.%s\n", VERT, nbEssais, RESET);
            return calculerScore(base, 2, nbEssais - 1, 5);
        }
    }
}

int Mastermind(void)
{
    int v[3] = {
        100 + rand() % 900,
        1000 + rand() % 9000,
        10000 + rand() % 90000
    };
    int x = -1;

    printf("\n=== Mastermind Algorithme ===\n");
    printf("Deviner le nombre secret en minimum d'essais :\n");
    printf("[1] Facile (3 chiffres)\n");
    printf("[2] Moyen (4 chiffres)\n");
    printf("[3] Difficile (5 chiffres)\n");
    printf("[0] Retour\n");

    while (!lireEntier("Donner le defi que vous voulez jouer : ", &x) || x < 0 || x > 3)
        printf("%sChoix invalide.%s\n", ROUGE, RESET);

    switch (x)
    {
    case 1:
        return jouerMastermind(v[0], PTS_MASTER_FACILE);
    case 2:
        return jouerMastermind(v[1], PTS_MASTER_MOYEN);
    case 3:
        return jouerMastermind(v[2], PTS_MASTER_DIFFICILE);
    default:
        return -1;
    }
}

/* ==================== 3. COURSE DE ROBOTS ==================== */

static const RobotLevel ROBOT_LEVELS[3] = {
    {
        "Facile",
        7,
        {
            "###########",
            "S.........#",
            "#.#######.#",
            "#.........#",
            "#.#########",
            "#.........E",
            "###########"
        },
        "RSSSSRRRRRRRRR",
        "RRRRRRRRRSSLLLLLLLLSSRRRRRRRRR"
    },
    {
        "Moyen",
        11,
        {
            "###################",
            "S.................#",
            "#####.#########.#.#",
            "#...#.#.......#.#.#",
            "#.#.#.#.#####.#.#.#",
            "#.#...#.#...#...#.#",
            "#.#####.#.#.#####.#",
            "#.#...#...#.#.#...#",
            "#.#.#.#####.#.#.###",
            "#...#.......#.....E",
            "###################"
        },
        "RRRRRRRRRRRRRRRRRSSSSSSLLSSRRR",
        "RRRRRSSSSLLNNLLSSSSSSRRNNRRSSRRRRRRNNNNLLSSLLNNNNRRRRRRSSRRNNNNRRSSSSSSLLSSRRR"
    },
    {
        "Difficile",
        15,
        {
            "###############################",
            "S.#.........#...#.......#.....#",
            "#.#####.###.#.#.###.###.#.###.#",
            "#.....#.#.....#...#...#.#.#...#",
            "#####.#.###.#####.###.#.#.#.#.#",
            "#.#...#...#.#...#...#.#.#.#.#.#",
            "#.#.#####.###.#.###.#.#.#.#.#.#",
            "#.#.#.....#...#...#...#.#.#.#.#",
            "#.#.#.#.###.#####.#####.###.#.#",
            "#.#.#.#.........#...#...#...#.#",
            "#.#.#############.#.#.###.###.#",
            "#...#...........#.#.#.....#.#.#",
            "#.###.#########.###.#######.#.#",
            "#.....#.......................E",
            "###############################"
        },
        "RSSRRRRSSLLSSSSSSLLSSRRRRNNRRRRRRRRRRSSRRRRRRRRRRRRRRR",
        "RSSRRRRSSLLSSSSSSLLSSRRRRNNRRRRRRRRRRSSRRRRNNNNLLNNLLNNLLSSLLSSLLLLNNRRNNLLNNNNRRRRSSRRNNRRSSRRSSRRSSRRNNNNLLNNRRRRSSSSSSSSLLSSRRRRNNRRNNNNNNRRSSSSSSSSSSR"
    }
};

void afficherLab(const RobotLevel *lvl)
{
    printf("\n=== Course de Robots -- %s ===\n", lvl->nom);
    for (int i = 0; i < lvl->nbLignes; i++)
        printf("%s\n", lvl->lab[i]);
    printf("\n");
}

int jouerRobot(const RobotLevel *lvl)
{
    char ch[256];
    int erreurs = 0;
    int meilleur = 0;

    afficherLab(lvl);
    printf("The robot starts at S and must reach E.\n"
           "N = haut, S = bas, L = gauche, R = droite (Q pour quitter)\n");

    while (1)
    {
        printf("Donnez la solution la plus courte (score actuel: %d) : ", meilleur);
        if (!lireLigne(ch, sizeof(ch)))
            return meilleur;

        for (int i = 0; ch[i] != '\0'; i++)
            ch[i] = (char)toupper((unsigned char)ch[i]);

        if (strcmp(ch, "Q") == 0)
            return meilleur;

        if (strcmp(ch, lvl->courte) == 0)
        {
            printf("%sCongratulation ! C'est la solution optimale.%s\n", VERT, RESET);
            int s = calculerScore(PTS_ROBOT, 5, erreurs, 10);
            if (s > meilleur)
                meilleur = s;
            return meilleur;
        }
        else if (strcmp(ch, lvl->longue) == 0)
        {
            int s = calculerScore(PTS_ROBOT / 2, 5, erreurs, 5);
            if (s > meilleur)
                meilleur = s;
            erreurs++;
            printf("%sCe chemin marche, mais ce n'est pas la solution optimale.%s (Score temporaire: %d)\n",
                   JAUNE, RESET, meilleur);
        }
        else
        {
            erreurs++;
            printf("%sIncorrecte, try again.%s (Erreurs: %d)\n", ROUGE, RESET, erreurs);
        }
    }
}

int CourseRobot(void)
{
    int x = -1;
    printf("\n=== Course de Robots ===\n");
    printf("[1] Facile\n");
    printf("[2] Moyen\n");
    printf("[3] Difficile\n");
    printf("[0] Retour\n");

    while (!lireEntier("Entrez la difficulte : ", &x) || x < 0 || x > 3)
        printf("%sChoix invalide.%s\n", ROUGE, RESET);

    if (x == 0)
        return -1;

    return jouerRobot(&ROBOT_LEVELS[x - 1]);
}

/* ==================== 4. TRI ULTIME ==================== */

void afficherTab(const int tab[], int n)
{
    printf("[ ");
    for (int i = 0; i < n; i++)
    {
        printf("%d", tab[i]);
        if (i < n - 1)
            printf(" | ");
    }
    printf(" ]\n");
}

void copierTableau(const int source[], int dest[], int n)
{
    for (int i = 0; i < n; i++)
        dest[i] = source[i];
}

void genererTableau(int tab[], int *n)
{
    *n = 4 + rand() % 5;
    for (int i = 0; i < *n; i++)
        tab[i] = 1 + rand() % 99;
}

void swapInt(int *a, int *b)
{
    int temp = *a;
    *a = *b;
    *b = temp;
}

int min3(int a, int b, int c)
{
    int m = a;
    if (b < m)
        m = b;
    if (c < m)
        m = c;
    return m;
}

void BubbleSort(int tab[], int n, Stats *s)
{
    for (int i = 0; i < n - 1; i++)
    {
        for (int j = 0; j < n - 1 - i; j++)
        {
            s->comparisons++;
            if (tab[j] > tab[j + 1])
            {
                swapInt(&tab[j], &tab[j + 1]);
                s->swaps++;
            }
        }
    }
}

void SelectionSort(int tab[], int n, Stats *s)
{
    for (int i = 0; i < n - 1; i++)
    {
        int minIndex = i;
        for (int j = i + 1; j < n; j++)
        {
            s->comparisons++;
            if (tab[j] < tab[minIndex])
                minIndex = j;
        }
        if (minIndex != i)
        {
            swapInt(&tab[i], &tab[minIndex]);
            s->swaps++;
        }
    }
}

void InsertionSort(int tab[], int n, Stats *s)
{
    for (int i = 1; i < n; i++)
    {
        int j = i;
        while (j > 0)
        {
            s->comparisons++;
            if (tab[j] < tab[j - 1])
            {
                swapInt(&tab[j], &tab[j - 1]);
                s->swaps++;
                j--;
            }
            else
            {
                break;
            }
        }
    }
}

void afficherPerf(const TriResult *r, int n)
{
    printf("\n========== PERFORMANCE ==========\n");
    printf("Algorithm   : %s\n", r->name);
    printf("Sorted array: ");
    afficherTab(r->sorted, n);
    printf("Comparisons : %d\n", r->stats.comparisons);
    printf("Swaps       : %d\n", r->stats.swaps);
    printf("Total ops   : %d\n", r->total);
    printf("=================================\n");
}

int menuTri(const int tab[], int n)
{
    TriResult results[3] = {
        { "Bubble Sort",    {0}, {0, 0}, 0 },
        { "Selection Sort", {0}, {0, 0}, 0 },
        { "Insertion Sort", {0}, {0, 0}, 0 }
    };

    copierTableau(tab, results[0].sorted, n);
    BubbleSort(results[0].sorted, n, &results[0].stats);
    results[0].total = results[0].stats.comparisons + results[0].stats.swaps;

    copierTableau(tab, results[1].sorted, n);
    SelectionSort(results[1].sorted, n, &results[1].stats);
    results[1].total = results[1].stats.comparisons + results[1].stats.swaps;

    copierTableau(tab, results[2].sorted, n);
    InsertionSort(results[2].sorted, n, &results[2].stats);
    results[2].total = results[2].stats.comparisons + results[2].stats.swaps;

    int bestCost = min3(results[0].total, results[1].total, results[2].total);

    printf("Find the BEST sorting method (fewest total operations) in 2 tries!\n");

    for (int attempt = 1; attempt <= 2; attempt++)
    {
        int choice = -1;
        printf("\n========== TRI ULTIME (Try %d/2) ==========\n", attempt);
        printf("1. Bubble Sort\n");
        printf("2. Selection Sort\n");
        printf("3. Insertion Sort\n");
        printf("0. Abandonner\n");

        while (!lireEntier("Choose the best algorithm (1-3, 0 to quit): ", &choice) ||
               choice < 0 || choice > 3)
            printf("%sChoix invalide.%s\n", ROUGE, RESET);

        if (choice == 0)
            return -1;

        const TriResult *r = &results[choice - 1];
        afficherPerf(r, n);

        if (r->total == bestCost)
        {
            printf("\n%sTri Ultime -- Victoire !%s\n", VERT, RESET);
            printf("Congratulations! You chose the best sorting method and WIN!\n");
            return calculerScore(PTS_TRI, PTS_TRI / 2, attempt - 1, 0);
        }
        else if (attempt == 1)
        {
            printf("\n%sWrong choice! Not the most efficient method. Retry (1 try left)!%s\n",
                   JAUNE, RESET);
        }
        else
        {
            printf("\n%sTri Ultime -- Perdu%s\n", ROUGE, RESET);
            printf("Wrong again! You LOSE!\n");
            printf("Best method(s) with %d total operations: ", bestCost);
            for (int i = 0; i < 3; i++)
            {
                if (results[i].total == bestCost)
                    printf("[%s] ", results[i].name);
            }
            printf("\n");
        }
    }
    return 0;
}

int TriUltime(void)
{
    int tab[MAX_TAB];
    int n = 0;

    genererTableau(tab, &n);
    printf("\nArray size: %d\n", n);
    printf("Generated array: ");
    afficherTab(tab, n);

    return menuTri(tab, n);
}

/* ==================== MAIN (LOGIN & MENU) ==================== */

int main(void)
{
    system("");
    srand((unsigned int)time(NULL));

    char currentPlayer[MAX_NOM];

    while (loginJoueur(currentPlayer, sizeof(currentPlayer)))
    {
        int num = -1;
        while (num != 0)
        {
            printf("\n================ Select a game -- %s ================\n"
                   "1 - Le Compte est Bon\n"
                   "2 - Mastermind Algorithme\n"
                   "3 - Course de Robots\n"
                   "4 - Tri Ultime\n"
                   "5 - Classement (meilleurs scores)\n"
                   "0 - Changer de joueur / Quitter\n"
                   "=======================================================\n",
                   currentPlayer);

            if (!lireEntier("Select a game (write a number) : ", &num))
            {
                num = -1;
                continue;
            }

            int score = -1;
            const char *jeu = "";

            switch (num)
            {
            case 1:
                score = BonCompte();
                jeu = "Compte";
                break;
            case 2:
                score = Mastermind();
                jeu = "Mastermind";
                break;
            case 3:
                score = CourseRobot();
                jeu = "Robot";
                break;
            case 4:
                score = TriUltime();
                jeu = "Tri";
                break;
            case 5:
                menuClassement();
                break;
            case 0:
                printf("Deconnexion de %s...\n", currentPlayer);
                break;
            default:
                printf("%sChoix invalide.%s\n", ROUGE, RESET);
                break;
            }

            if (score >= 0)
                finishGame(currentPlayer, jeu, score);
        }
    }

    printf("Au revoir !\n");
    return 0;
}
