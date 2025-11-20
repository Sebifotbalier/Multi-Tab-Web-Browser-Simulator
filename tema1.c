/*MORARU Sorin-Sebastian  -  313CC*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Structura pentru o pagina web */
struct page
{
    int id;
    char url[50];
    char *description;
};

/* Structura pentru un nod din stiva */
struct stiva_node
{
    struct page *page;       /* pagina */
    struct stiva_node *next; /* urmatorul nod */
};

/* Structura pentru o stiva - folosita pentru istoricul paginilor */
struct stiva
{
    struct stiva_node *top; /* varful stivei */
    int size;               /* cate elemente sunt in stiva */
};

/* Structura pentru un tab de browser */
struct tab
{
    int id;
    struct page *curentPage;
    struct stiva *backwardStiva; /* stiva pentru paginile vizitate anterior */
    struct stiva *forwardStiva;  /* stiva pentru paginile din care ne-am intors */
};

/* Structura pentru un nod din lista dublu inlantuita de taburi */
struct tab_node
{
    struct tab *tab;
    struct tab_node *prev; /* nodul anterior */
    struct tab_node *next; /* nodul urmator */
};

/* Structura pentru lista circulara de taburi */
struct tabsList
{
    struct tab_node *santinela; /* santinela pentru lista circulara */
    int size;                   /* numarul de taburi */
};

/* Structura pentru browser */
struct browser
{
    struct tab *curent;   /* tabul curent activ */
    struct tabsList list; /* lista de taburi */
    int nextTabID;        /* urmatorul ID disponibil pentru taburi */
};

/* ---- Functii pentru gestionarea stivei ---- */

/* Creeaza o stiva noua
 * Return: pointer la stiva creata sau NULL in caz de eroare */
struct stiva *createStiva()
{
    struct stiva *st = (struct stiva *)malloc(sizeof(struct stiva)); /* alocare memorie */
    if (st == NULL)
    {
        return NULL; /* eroare de alocare */
    }
    st->top = NULL; /* initializare varf */
    st->size = 0;   /* initializare dimensiune */
    return st;
}

/* Adauga o pagina in varful stivei
 * Parametri:
 *   st - stiva in care se adauga
 *   pg - pagina care se adauga
 * Return: 1 pentru succes, 0 pentru eroare */
int push(struct stiva *st, struct page *pg)
{
    if (st == NULL || pg == NULL)
    {
        return 0; /* validare parametri */
    }

    struct stiva_node *newNode = (struct stiva_node *)malloc(sizeof(struct stiva_node));
    if (newNode == NULL)
    {
        return 0; /* eroare de alocare */
    }

    /* adaug pagina in varful stivei */
    newNode->page = pg;      /* pagina curenta */
    newNode->next = st->top; /* urmatorul nod devine varful stivei */
    st->top = newNode;       /* actualizez varful stivei */
    st->size++;              /* cresc dimensiunea stivei */
    return 1;                /* operatie reusita */
}

/* Extrage pagina din varful stivei
 * Parametri:
 *   st - stiva din care se extrage
 * Return: pointer la pagina sau NULL daca stiva e goala */
struct page *pop(struct stiva *st)
{
    if (st == NULL || st->top == NULL)
    {
        return NULL; /* stiva goala sau inexistenta */
    }

    /* extrag pagina din varful stivei */
    struct stiva_node *temp = st->top; /* nodul de la varf */
    struct page *pg = temp->page;      /* pagina curenta */
    st->top = st->top->next;           /* actualizez varful stivei */
    free(temp);
    st->size--; /* scad dimensiunea stivei */
    return pg;
}

/* Goleste stiva (fara a elibera paginile)
 * Parametri:
 *   st - stiva care se goleste */
void clearStiva(struct stiva *st)
{
    if (st == NULL)
    {
        return;
    }

    /* eliberez fiecare nod, pastrand paginile (nu le dezaloc) */
    while (st->top != NULL)
    {
        struct stiva_node *temp = st->top;
        st->top = st->top->next;
        free(temp);
    }
    st->size = 0;
}

/* Elibereaza memoria folosita de stiva
 * Parametri:
 *   st - stiva care se elibereaza */
void freeStiva(struct stiva *st)
{
    if (st == NULL)
    {
        return;
    }

    clearStiva(st); /* golesc stiva */
    free(st);       /* eliberez memoria pentru stiva */
}

/* ---- Functii pentru gestionarea paginilor ---- */

/* Creeaza o pagina web noua
 * Parametri:
 *   id - identificatorul paginii
 *   url - URL-ul paginii
 *   description - descrierea paginii
 * Return: pointer la pagina creata sau NULL in caz de eroare */
struct page *createPage(int id, const char *url, const char *description)
{
    if (url == NULL || description == NULL)
    {
        return NULL;
    }

    struct page *pg = (struct page *)malloc(sizeof(struct page));
    if (pg == NULL)
    {
        return NULL; /* eroare de alocare */
    }

    /* initializare campuri */
    pg->id = id;
    strncpy(pg->url, url, 49); /* copiez URL-ul (maxim 49 caractere) */
    pg->url[49] = '\0';        /* asigur terminarea corecta a stringului */

    /* aloc memorie pentru descriere */
    size_t desc_len = strlen(description) + 1; /* +1 pentru terminatorul de șir */
    pg->description = (char *)malloc(desc_len * sizeof(char));
    if (pg->description == NULL)
    {
        free(pg);
        return NULL; /* eroare de alocare */
    }
    strcpy(pg->description, description);

    return pg;
}

/* Elibereaza memoria folosita de o pagina
 * Parametri:
 *   pg - pagina care se elibereaza */
void freePage(struct page *pg)
{
    if (pg == NULL)
    {
        return;
    }

    /* eliberez memoria pentru descriere si apoi pentru pagina */
    if (pg->description != NULL)
    {
        free(pg->description);
    }
    free(pg);
}

/* ---- Functii pentru gestionarea taburilor ---- */

/* Creeaza un tab nou
 * Parametri:
 *   id - identificatorul tabului
 *   defaultPage - pagina initiala a tabului
 * Return: pointer la tabul creat sau NULL in caz de eroare */
struct tab *createTab(int id, struct page *defaultPage)
{
    if (defaultPage == NULL)
    {
        return NULL;
    }

    struct tab *tb = (struct tab *)malloc(sizeof(struct tab));
    if (tb == NULL)
    {
        return NULL; /* eroare de alocare */
    }

    /* initializare campuri */
    tb->id = id;
    tb->curentPage = defaultPage;

    /* creez stive pentru istoricul inainte/inapoi */
    tb->backwardStiva = createStiva();
    tb->forwardStiva = createStiva();

    /* verific daca stivele s-au creat cu succes */
    if (tb->backwardStiva == NULL || tb->forwardStiva == NULL)
    {
        if (tb->backwardStiva != NULL)
        {
            freeStiva(tb->backwardStiva); /* eliberez stiva */
        }
        if (tb->forwardStiva != NULL)
        {
            freeStiva(tb->forwardStiva);
        }
        free(tb);
        return NULL;
    }

    return tb;
}

/* Elibereaza memoria folosita de un tab
 * Parametri:
 *   tb - tabul care se elibereaza
 *   freePages - flag care indica daca se elibereaza si paginile (1) sau nu (0) */
void freeTab(struct tab *tb, int freePages)
{
    if (tb == NULL)
    {
        return;
    }

    /* eliberez pagina curent daca e necesar */
    if (freePages && tb->curentPage != NULL)
    {
        freePage(tb->curentPage);
    }

    /* eliberez stivele */
    freeStiva(tb->backwardStiva);
    freeStiva(tb->forwardStiva);

    /* eliberez tabul */
    free(tb);
}

/* ---- Functii pentru gestionarea browserului ---- */

/* Creeaza un browser nou
 * Parametri:
 *   defaultPage - pagina initiala a browserului
 * Return: pointer la browserul creat sau NULL in caz de eroare */
struct browser *createBrowser(struct page *defaultPage)
{
    if (defaultPage == NULL)
    {
        return NULL;
    }

    struct browser *br = (struct browser *)malloc(sizeof(struct browser));
    if (br == NULL)
    {
        return NULL; /* eroare de alocare */
    }

    /* Initializez lista circulara de taburi cu santinela */
    br->list.santinela = (struct tab_node *)malloc(sizeof(struct tab_node));
    if (br->list.santinela == NULL)
    {
        free(br);
        return NULL;
    }

    /* setez santinela sa pointeze la ea insasi (lista goala) */
    br->list.santinela->tab = NULL;
    br->list.santinela->next = br->list.santinela;
    br->list.santinela->prev = br->list.santinela;
    br->list.size = 0;

    /* Initializez ID-ul pentru urmatoarele taburi */
    br->nextTabID = 1; /* ID-ul 0 e rezervat pentru tabul initial */

    /* Creez tabul initial (ID 0) - mereu prezent */
    struct tab *initialTab = createTab(0, defaultPage);
    if (initialTab == NULL)
    {
        free(br->list.santinela);
        free(br);
        return NULL;
    }

    /* Adaug tabul initial in lista de taburi */
    struct tab_node *tabNode = (struct tab_node *)malloc(sizeof(struct tab_node));
    if (tabNode == NULL)
    {
        freeTab(initialTab, 0);
        free(br->list.santinela);
        free(br);
        return NULL;
    }

    /* inserez noul nod in lista circulara */
    tabNode->tab = initialTab;
    tabNode->next = br->list.santinela;
    tabNode->prev = br->list.santinela;
    br->list.santinela->next = tabNode;
    br->list.santinela->prev = tabNode;
    br->list.size = 1;

    /* Setez tabul curent */
    br->curent = initialTab;

    return br;
}

/* Elibereaza memoria folosita de browser
 * Parametri:
 *   br - browserul care se elibereaza
 *   freePages - flag care indica daca se elibereaza si paginile (1) sau nu (0) */
void freeBrowser(struct browser *br, int freePages)
{
    if (br == NULL)
    {
        return;
    }

    /* Eliberez toate nodurile din lista de taburi */
    struct tab_node *curent = br->list.santinela->next;
    while (curent != br->list.santinela)
    {
        struct tab_node *next = curent->next;
        freeTab(curent->tab, freePages);
        free(curent);
        curent = next;
    }

    /* Eliberez santinela si browserul */
    free(br->list.santinela);
    free(br);
}

/* ---- IMPLEMENTAREA CELOR 10 OPERATII DE BROWSER ---- */

/* 1. NEW_TAB - Creeaza un nou tab in browser
 * Parametri:
 *   br - browserul in care se creeaza tabul
 *   defaultPage - pagina initiala a tabului
 * Return: 1 pentru succes, 0 pentru eroare */
int new_tab(struct browser *br, struct page *defaultPage)
{
    if (br == NULL || defaultPage == NULL)
    {
        return 0;
    }

    /* Creez tabul cu ID-ul urmator disponibil */
    struct tab *newTab = createTab(br->nextTabID, defaultPage);
    if (newTab == NULL)
    {
        return 0;
    }

    /* Incrementez ID-ul pentru urmatorul tab */
    br->nextTabID++;

    /* Creez nodul pentru lista */
    struct tab_node *newNode = (struct tab_node *)malloc(sizeof(struct tab_node));
    if (newNode == NULL)
    {
        freeTab(newTab, 0);
        return 0;
    }
    newNode->tab = newTab;

    /* Adaug tabul la sfarsitul listei (inainte de santinela) */
    newNode->next = br->list.santinela;
    newNode->prev = br->list.santinela->prev; /* nodul anterior la santinela */
    br->list.santinela->prev->next = newNode; /* nodul anterior la santinela va pointeaza la noul tab */
    br->list.santinela->prev = newNode;       /* santinela va pointeaza la noul tab */
    br->list.size++;

    /* Activez noul tab */
    br->curent = newTab;

    return 1;
}

/* 2. CLOSE - Inchide tabul curent
 * Parametri:
 *   br - browserul din care se inchide tabul
 * Return: 1 pentru succes, 0 pentru eroare/interzis */
int close_tab(struct browser *br)
{
    if (br == NULL || br->curent == NULL)
    {
        return 0;
    }

    /* Nu pot inchide tabul 0 (tab-ul principal) */
    if (br->curent->id == 0)
    {
        return 0;
    }

    /* Gasesc nodul tabului curent */
    struct tab_node *curentNode = br->list.santinela->next; /* nodul urmator la santinela */
    while (curentNode != br->list.santinela && curentNode->tab != br->curent)
    {
        curentNode = curentNode->next;
    }

    if (curentNode == br->list.santinela)
    { /* Nu am gasit tabul */
        return 0;
    }

    /* Determin noul tab curent (prefer tabul din stanga) */
    if (curentNode->prev != br->list.santinela)
    {
        br->curent = curentNode->prev->tab;
    }
    else if (curentNode->next != br->list.santinela)
    {
        br->curent = curentNode->next->tab;
    }
    else
    {
        br->curent = NULL; /* Nu ar trebui sa se intample (tab 0 e mereu prezent) */
    }

    /* Elimin nodul din lista */
    curentNode->prev->next = curentNode->next;
    curentNode->next->prev = curentNode->prev;
    br->list.size--;

    /* Eliberez memoria */
    freeTab(curentNode->tab, 0);
    free(curentNode);

    return 1; /* Operatie reusita */
}

/* 3. OPEN <ID> - Activeaza tabul cu ID-ul specificat
 * Parametri:
 *   br - browserul in care se face operatia
 *   tab_id - ID-ul tabului care trebuie activat
 * Return: 1 pentru succes, 0 pentru eroare */
int open_tab(struct browser *br, int tab_id)
{
    if (br == NULL)
    {
        return 0; /* Eroare */
    }

    /* Caut tabul cu ID-ul dat */
    struct tab_node *curent = br->list.santinela->next;
    while (curent != br->list.santinela)
    {
        if (curent->tab->id == tab_id)
        {
            br->curent = curent->tab; /* Am gasit tabul, il activez */
            return 1;                 /* Succes */
        }
        curent = curent->next;
    }

    return 0; /* Eroare - tabul nu a fost gasit */
}

/* 4. NEXT - Trece la urmatorul tab
 * Parametri:
 *   br - browserul in care se face operatia
 * Return: 1 pentru succes, 0 pentru eroare */
int next_tab(struct browser *br)
{
    if (br == NULL || br->curent == NULL)
    {
        return 0;
    }

    /* Gasesc nodul tabului curent */
    struct tab_node *curentNode = br->list.santinela->next; /* nodul urmator la santinela */
    while (curentNode != br->list.santinela)
    {
        if (curentNode->tab == br->curent)
        {
            break;
        }
        curentNode = curentNode->next;
    }

    if (curentNode == br->list.santinela)
    {
        return 0; /* Tabul curent nu a fost gasit in lista */
    }

    /* Trec la urmatorul tab (sau primul, daca suntem la final) */
    if (curentNode->next != br->list.santinela)
    {
        br->curent = curentNode->next->tab;
    }
    else
    {
        br->curent = br->list.santinela->next->tab; /* Lista circulara */
    }

    return 1;
}

/* 5. PREV - Trece la tabul anterior
 * Parametri:
 *   br - browserul in care se face operatia
 * Return: 1 pentru succes, 0 pentru eroare */
int prev_tab(struct browser *br)
{
    if (br == NULL || br->curent == NULL)
    {
        return 0;
    }

    /* Gasesc nodul tabului curent */
    struct tab_node *curentNode = br->list.santinela->next;
    while (curentNode != br->list.santinela)
    {
        if (curentNode->tab == br->curent)
        {
            break;
        }
        curentNode = curentNode->next;
    }

    if (curentNode == br->list.santinela)
    {
        return 0; /* Tabul curent nu a fost gasit in lista */
    }

    /* Trec la tabul anterior (sau ultimul, daca suntem la inceput) */
    if (curentNode->prev != br->list.santinela)
    {
        br->curent = curentNode->prev->tab;
    }
    else
    {
        br->curent = br->list.santinela->prev->tab; /* Lista circulara */
    }

    return 1;
}

/* 6. PAGE <ID> - Deschide pagina cu ID-ul specificat in tabul curent
 * Parametri:
 *   br - browserul in care se face operatia
 *   pg - pagina care va fi deschisa
 * Return: 1 pentru succes, 0 pentru eroare */
int page_tab(struct browser *br, struct page *pg)
{
    if (br == NULL || br->curent == NULL || pg == NULL)
    {
        return 0;
    }

    /* Salvez pagina curent in istoricul backward */
    if (br->curent->curentPage != NULL)
    {
        if (!push(br->curent->backwardStiva, br->curent->curentPage))
        {
            return 0; /* Eroare la adaugarea in stiva */
        }
    }

    /* Golesc stiva forward (cand navighez la o pagina noua) */
    clearStiva(br->curent->forwardStiva);

    /* Setez noua pagina curent */
    br->curent->curentPage = pg;

    return 1; /* Operatie reusita */
}

/* 7. BACKWARD - Navigheaza la pagina anterioara
 * Parametri:
 *   br - browserul in care se face operatia
 * Return: 1 pentru succes, 0 pentru eroare/imposibil */
int backward_tab(struct browser *br)
{
    if (br == NULL || br->curent == NULL)
    {
        return 0; /* Eroare */
    }

    /* Verific daca am pagini in istoric */
    if (br->curent->backwardStiva->top == NULL)
    {
        return 0; /* Nu pot merge inapoi */
    }

    /* Mut pagina curent in stiva forward */
    if (!push(br->curent->forwardStiva, br->curent->curentPage))
    {
        return 0; /* Eroare la adaugarea in stiva */
    }

    /* Scot o pagina din stiva backward si o setez ca pagina curent */
    br->curent->curentPage = pop(br->curent->backwardStiva);
    if (br->curent->curentPage == NULL)
    {
        return 0; /* Nu ar trebui sa se intample daca avem date valide */
    }

    return 1; /* Succes */
}

/* 8. FORWARD - Navigheaza la pagina urmatoare
 * Parametri:
 *   br - browserul in care se face operatia
 * Return: 1 pentru succes, 0 pentru eroare/imposibil */
int forward_tab(struct browser *br)
{
    if (br == NULL || br->curent == NULL)
    {
        return 0; /* Eroare */
    }

    /* Verific daca am pagini in stiva forward */
    if (br->curent->forwardStiva->top == NULL)
    {
        return 0; /* Nu pot merge inainte */
    }

    /* Mut pagina curent in stiva backward */
    if (!push(br->curent->backwardStiva, br->curent->curentPage))
    {
        return 0; /* Eroare la adaugarea in stiva */
    }

    /* Scot o pagina din stiva forward si o setez ca pagina curent */
    br->curent->curentPage = pop(br->curent->forwardStiva);
    if (br->curent->curentPage == NULL)
    {
        return 0; /* Nu ar trebui sa se intample daca avem date valide */
    }

    return 1; /* Succes */
}

/* 9. PRINT - Afiseaza toate ID-urile taburilor si descrierea paginii curente
 * Parametri:
 *   br - browserul pentru care se face afisarea
 *   output - fisierul in care se face afisarea
 * Return: 1 pentru succes, 0 pentru eroare */
int print_browser(struct browser *br, FILE *output)
{
    if (br == NULL || br->curent == NULL || output == NULL)
    {
        return 0;
    }

    /* Gasesc tabul curent in lista */
    struct tab_node *curent_node = br->list.santinela->next;
    while (curent_node != br->list.santinela && curent_node->tab != br->curent)
    {
        curent_node = curent_node->next;
    }

    if (curent_node == br->list.santinela)
    { /* Nu am gasit tabul curent */
        return 0;
    }

    /* Afisez ID-urile taburilor, incepand cu cel curent */
    struct tab_node *node = curent_node;
    int first = 1;
    do
    {
        if (!first)
        {
            fprintf(output, " "); /* Spatiu intre ID-uri */
        }
        fprintf(output, "%d", node->tab->id);

        /* Trec la urmatorul tab (circular) */
        node = node->next;
        if (node == br->list.santinela)
        {
            node = node->next; /* Sar peste santinela */
        }

        first = 0;
    } while (node != curent_node); /* Pana revin la tabul de start */

    /* Afisez descrierea paginii curente */
    fprintf(output, "\n%s", br->curent->curentPage->description);

    return 1;
}

/* 10. PRINT_HISTORY <ID> - Afiseaza istoricul tabului cu ID-ul specificat
 * Parametri:
 *   br - browserul pentru care se face afisarea
 *   id - ID-ul tabului pentru care se afiseaza istoricul
 *   output - fisierul in care se face afisarea
 * Return: 1 pentru succes, 0 pentru eroare */
int print_history(struct browser *br, int id, FILE *output)
{
    if (br == NULL || output == NULL)
    {
        return 0;
    }

    /* Caut tabul cu ID-ul dat */
    struct tab *targetTab = NULL;
    struct tab_node *curent = br->list.santinela->next; /* nodul urmator la santinela */
    while (curent != br->list.santinela)
    {
        if (curent->tab->id == id)
        {
            targetTab = curent->tab;
            break;
        }
        curent = curent->next;
    }

    if (targetTab == NULL)
    { /* Nu am gasit tabul */
        return 0;
    }

    struct page **forwardPages = NULL;  /* Vector pentru paginile forward */
    struct page **backwardPages = NULL; /* Vector pentru paginile backward */

    /* Afisez paginile din stiva forward (daca exista) */
    if (targetTab->forwardStiva->size > 0)
    {
        /* Aloc un vector temporar pentru a inversa ordinea */
        forwardPages = malloc(targetTab->forwardStiva->size * sizeof(struct page *));
        if (forwardPages == NULL)
        {
            return 0; /* Eroare de alocare */
        }

        /* Salvez paginile din stiva in vector (de la cea mai noua la cea mai veche) */
        struct stiva_node *node = targetTab->forwardStiva->top;
        int i;
        for (i = 0; i < targetTab->forwardStiva->size && node != NULL; i++)
        {
            forwardPages[i] = node->page;
            node = node->next;
        }

        /* Afisez paginile in ordine inversa (de la cea mai veche la cea mai noua) */
        for (i = targetTab->forwardStiva->size - 1; i >= 0; i--)
        {
            fprintf(output, "%s\n", forwardPages[i]->url);
        }

        free(forwardPages);
    }

    /* Afisez pagina curent (intotdeauna) */
    if (targetTab->curentPage != NULL)
    {
        fprintf(output, "%s\n", targetTab->curentPage->url);
    }

    /* Afisez paginile din stiva backward (daca exista) */
    if (targetTab->backwardStiva->size > 0)
    {
        /* Aloc un vector temporar pentru procesare */
        backwardPages = malloc(targetTab->backwardStiva->size * sizeof(struct page *));
        if (backwardPages == NULL)
        {
            return 0; /* Eroare de alocare */
        }

        /* Salvez paginile din stiva in vector */
        struct stiva_node *node = targetTab->backwardStiva->top;
        int i;
        for (i = 0; i < targetTab->backwardStiva->size && node != NULL; i++)
        {
            backwardPages[i] = node->page;
            node = node->next;
        }

        /* Afisez paginile in ordinea stivei (de la cea mai noua la cea mai veche) */
        for (i = 0; i < targetTab->backwardStiva->size; i++)
        {
            fprintf(output, "%s\n", backwardPages[i]->url);
        }

        free(backwardPages);
    }

    return 1; /* Operatie reusita */
}

/* Functia principala - gestioneaza intreaga executie a programului
 * Citeste datele de intrare, creeaza resursele necesare si executa operatiile
 * Parametri: nu are
 * Return: 0 pentru executie reusita, 1 pentru eroare */
int main()
{
    FILE *inputFile = fopen("tema1.in", "r");
    FILE *outputFile = fopen("tema1.out", "w");

    /* Verific deschiderea fisierelor */
    if (inputFile == NULL || outputFile == NULL)
    {
        if (inputFile != NULL)
            fclose(inputFile);
        if (outputFile != NULL)
            fclose(outputFile);
        return 1; /* Eroare la deschiderea fisierelor */
    }

    /* Creez pagina implicita (pagina de start) */
    struct page *defaultPage = createPage(0, "https://acs.pub.ro/", "Computer Science\n");
    if (defaultPage == NULL)
    {
        fclose(inputFile);
        fclose(outputFile);
        return 1;
    }

    /* Creez browserul cu pagina implicita */
    struct browser *browser = createBrowser(defaultPage);
    if (browser == NULL)
    {
        freePage(defaultPage);
        fclose(inputFile);
        fclose(outputFile);
        return 1;
    }

    /* Citesc numarul de pagini disponibile */
    int numPages;
    fscanf(inputFile, "%d", &numPages);

    /* Aloc memorie pentru vectorul de pointeri la pagini */
    struct page **pages = (struct page **)malloc((numPages + 1) * sizeof(struct page *));
    if (pages == NULL)
    {
        freeBrowser(browser, 0);
        freePage(defaultPage);
        fclose(inputFile);
        fclose(outputFile);
        return 1;
    }

    /* Prima pagina e cea implicita */
    pages[0] = defaultPage;

    /* Citesc restul paginilor */
    for (int i = 1; i <= numPages; i++)
    {
        int id;
        char url[50];
        char description[1000]; /* Buffer pentru descriere */

        fscanf(inputFile, "%d", &id);
        fscanf(inputFile, "%s", url);

        /* Citesc descrierea (inclusiv spatii, pana la newline) */
        fgets(description, sizeof(description), inputFile); /* Consum newline-ul dupa URL */
        fgets(description, sizeof(description), inputFile); /* Acum citesc descrierea */

        /* Creez pagina si o salvez in vector */
        pages[i] = createPage(id, url, description);
        if (pages[i] == NULL)
        {
            /* Eliberez memoria pentru paginile deja create */
            for (int j = 0; j < i; j++)
            {
                if (j != 0)
                { /* Nu eliberez pagina implicita inca */
                    freePage(pages[j]);
                }
            }

            free(pages);
            freeBrowser(browser, 0);
            freePage(defaultPage);
            fclose(inputFile);
            fclose(outputFile);
            return 1;
        }
    }

    /* Citesc numarul de operatii */
    int numOperations;
    fscanf(inputFile, "%d", &numOperations);

    /* Procesez operatiile una cate una */
    for (int i = 0; i < numOperations; i++)
    {
        char operation[20];
        fscanf(inputFile, "%s", operation);

        /* Verific fiecare tip de operatie */
        if (strcmp(operation, "NEW_TAB") == 0)
        {
            new_tab(browser, defaultPage);
        }
        else if (strcmp(operation, "CLOSE") == 0)
        {
            if (!close_tab(browser))
            {
                fprintf(outputFile, "403 Forbidden\n");
            }
        }
        else if (strcmp(operation, "OPEN") == 0)
        {
            int id;
            fscanf(inputFile, "%d", &id);
            if (!open_tab(browser, id))
            {
                fprintf(outputFile, "403 Forbidden\n");
                fflush(outputFile); /* Fortez scrierea imediata */
            }
        }
        else if (strcmp(operation, "NEXT") == 0)
        {
            next_tab(browser);
        }
        else if (strcmp(operation, "PREV") == 0)
        {
            prev_tab(browser);
        }
        else if (strcmp(operation, "PAGE") == 0)
        {
            int id;
            fscanf(inputFile, "%d", &id);

            /* Caut pagina cu ID-ul specificat */
            struct page *targetPage = NULL;
            for (int j = 0; j <= numPages; j++)
            {
                if (pages[j]->id == id)
                {
                    targetPage = pages[j];
                    break;
                }
            }

            if (targetPage == NULL || !page_tab(browser, targetPage))
            {
                fprintf(outputFile, "403 Forbidden\n");
            }
        }
        else if (strcmp(operation, "BACKWARD") == 0)
        {
            if (!backward_tab(browser))
            {
                fprintf(outputFile, "403 Forbidden\n");
            }
        }
        else if (strcmp(operation, "FORWARD") == 0)
        {
            if (!forward_tab(browser))
            {
                fprintf(outputFile, "403 Forbidden\n");
            }
        }
        else if (strcmp(operation, "PRINT") == 0)
        {
            print_browser(browser, outputFile);
        }
        else if (strcmp(operation, "PRINT_HISTORY") == 0)
        {
            int id;
            fscanf(inputFile, "%d", &id);
            if (!print_history(browser, id, outputFile))
            {
                fprintf(outputFile, "403 Forbidden\n");
            }
        }
    }

    /* Eliberez toata memoria alocata */
    for (int i = 1; i <= numPages; i++)
    {
        freePage(pages[i]);
    }

    free(pages);
    freeBrowser(browser, 0);
    freePage(defaultPage);

    fclose(inputFile);
    fclose(outputFile);

    return 0;
}