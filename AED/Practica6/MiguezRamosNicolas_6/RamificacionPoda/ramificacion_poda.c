#include <stdio.h>
#include <string.h>
#include "ramificacion_poda.h"

// FUNCIONES PRIVADAS AUXILIARES PARA COTAS PRECISAS

// Devuelve valor asignación voraz (D76)
static int _AsignacionVoraz(NODO x, int B[][N])
{
    int Bmax, tmax;
    int benef = x.bact;

    for (int i = x.nivel + 1; i < N; i++)
    {
        Bmax = -1;
        tmax = -1;
        for (int j = 0; j < N; j++)
        {
            if (!x.usadas[j] && B[i][j] > Bmax)
            {
                Bmax = B[i][j];
                tmax = j;
            }
        }
        x.usadas[tmax] = 1;
        benef += Bmax;
    }
    return benef;
}

// Devuelve valor máximas visualizaciones (D77)
static int _MaximosActividades(NODO x, int B[][N])
{
    int Bmax;
    int benef = x.bact;

    for (int i = x.nivel + 1; i < N; i++)
    {
        Bmax = -1;
        for (int j = 0; j < N; j++)
        {
            if (!x.usadas[j] && B[i][j] > Bmax)
            {
                Bmax = B[i][j];
            }
        }
        benef += Bmax;
    }
    return benef;
}

// Calcula la solución voraz cuando CI == CS
static NODO _SolAsignacionVoraz(NODO x, int B[][N], int *nNodos)
{
    int Bmax; // Para cada fila, beneficio máximo entre las actividades no usadas
    int tmax; // Para cada nivel, actividad no usada de mayor beneficio

    for (int i = x.nivel + 1; i < N; i++)
    {
        Bmax = -1;
        tmax = -1;
        for (int j = 0; j < N; j++)
        {
            if (!x.usadas[j] && B[i][j] > Bmax)
            {
                Bmax = B[i][j];
                tmax = j;
            }
        }
        x.tupla[i] = tmax;
        x.usadas[tmax] = 1;
        x.bact = x.bact + Bmax;
        (*nNodos)++;
        x.n = *nNodos;
    }
    x.nivel = N - 1; // Necesario para que después pueda verificarse como solución
    return x;
}

// FUNCIONES PARA CALCULAR COTAS Y BENEFICIO

// Beneficio estimado trivial-precisa
void BE(NODO *x)
{
    x->BE = (x->CI + x->CS) / 2.0f;
}

// Cota inferior estimación trivial (D75)
void CI_trivial(NODO *x)
{
    x->CI = (float)x->bact;
}

// Cota superior estimación trivial (D75)
void CS_trivial(NODO *x, int maxB)
{
    x->CS = (float)(x->bact + (N - 1 - x->nivel) * maxB);
}

// Cota inferior estimación precisa (D76)
void CI_precisa(NODO *x, int B[][N])
{
    x->CI = (float)_AsignacionVoraz(*x, B);
}

// Cota superior estimación precisa (D77)
void CS_precisa(NODO *x, int B[][N])
{
    x->CS = (float)_MaximosActividades(*x, B);
}

// FUNCIONES NECESARIAS PARA PROCEDIMIENTO DE RyP

// Determina si x es solución (D74)
int Solucion(NODO x)
{
    return x.nivel == N - 1;
}

// Devuelve nodo según estrategia MB-LIFO y lo elimina de la lista
NODO Seleccionar(TLISTA *LNV)
{
    TPOSICION p = primeroLista(*LNV);
    TPOSICION posMejor = p;
    NODO actual, mejor;

    recuperarElementoLista(*LNV, posMejor, &mejor);
    p = siguienteLista(*LNV, p);

    while (p != finLista(*LNV))
    {
        recuperarElementoLista(*LNV, p, &actual);
        if (actual.BE > mejor.BE)
        {
            mejor = actual;
            posMejor = p;
        }
        p = siguienteLista(*LNV, p);
    }

    suprimirElementoLista(LNV, posMejor);
    return mejor;
}

// Calcula el beneficio máximo de la matriz B para CS_trivial
static int calcularMaxB(int B[][N])
{
    int maxB = B[0][0];
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            if (B[i][j] > maxB)
            {
                maxB = B[i][j];
            }
        }
    }
    return maxB;
}

// Imprime el resumen final con el formato exacto del guion
static void imprimirResumen(NODO sol, int nNodos, int nExtraidos)
{
    const char *creadores[7] = {
        "LunaByte", "KiroBeat", "NekoRush", "AdaLoop",
        "PixelNova", "CodeSpark", "TechnoWave"};
    const char *actividades[7] = {
        "Directo cooperativo",
        "Taller de musica digital",
        "Torneo de videojuegos",
        "Podcast tecnologico",
        "Exposicion de arte digital",
        "Taller de desarrollo de videojuegos",
        "Concierto de musica electronica"};

    printf("LNV VACIA\n");
    printf("Actividades asignadas:\n");
    for (int i = 0; i < N; i++)
    {
        printf("Creador %d (%s) --> Actividad %d (%s)\n",
               i + 1, creadores[i], sol.tupla[i] + 1, actividades[sol.tupla[i]]);
    }
    printf("Beneficio optimo=%d\n", sol.bact);
    printf("Numero de nodos explorados (cotas calculadas y asignaciones voraces): %d\n", nNodos);
    printf("\tNodos extraidos de la LNV: %d\n\n", nExtraidos);
}

// PROCEDIMIENTOS PRINCIPALES DE RAMIFICACIÓN Y PODA

void AsignacionTrivial(int B[][N], int s[], int *nNodos)
{
    // INICIALIZACIONES
    TLISTA LNV;           // Lista de nodos vivos
    NODO raiz, x, y, sol; // Nodos raíz, seleccionado (x), hijo de x (y) y solución (sol)
    float C = 0;          // Variable de poda
    int maxB = calcularMaxB(B);
    int nExtraidos = 0;

    printf("----------- RAMIFICACION Y PODA -----------\n");
    printf("---------- RESULTADOS CON ESTIMACIONES TRIVIALES ----------\n");
    printf("\tNodos explorados con estimaciones triviales:\n");

    // Inicialización nodo raíz (diapositiva 79)
    raiz.bact = 0;
    raiz.nivel = -1;
    for (int i = 0; i < N; i++)
    {
        raiz.tupla[i] = -1;
        raiz.usadas[i] = 0;
    }
    CI_trivial(&raiz);
    CS_trivial(&raiz, maxB);
    BE(&raiz);
    (*nNodos)++;
    raiz.n = *nNodos;

    // Inicialización beneficio acumulado de la solución (valor menor que cualquiera)
    sol.bact = -1;

    // Inicialización variable de poda (diapositiva 86)
    C = raiz.CI;

    // Inicialización lista de nodos vivos (diapositiva 86)
    crearLista(&LNV);
    insertarElementoLista(&LNV, primeroLista(LNV), raiz);
    printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->entra en LNV\n",
           raiz.n, raiz.CI, raiz.BE, raiz.CS);

    while (!esListaVacia(LNV))
    {
        x = Seleccionar(&LNV); // Selecciona x y lo elimina de LNV
        nExtraidos++;

        if (x.CS > C)
        { // RAMIFICAMOS: GENERAMOS CADA HIJO
            printf("Ramifico nodo %d\n", x.n);
            for (int i = 0; i < N; i++)
            {
                y.nivel = x.nivel + 1;
                memcpy(y.tupla, x.tupla, sizeof(x.tupla));
                memcpy(y.usadas, x.usadas, sizeof(x.usadas));

                if (!x.usadas[i])
                {                         // NODO VÁLIDO
                    y.tupla[y.nivel] = i; // Actividad 'i' a creador 'nivel'
                    y.usadas[i] = 1;
                    y.bact = x.bact + B[y.nivel][i];

                    // Calcular CI, CS y BE triviales para nodo y
                    CI_trivial(&y);
                    CS_trivial(&y, maxB);
                    BE(&y);

                    // Incrementar el número de nodos y almacenarlo en y.n
                    (*nNodos)++;
                    y.n = *nNodos;

                    if (Solucion(y) && y.bact > sol.bact)
                    { // y es solución
                        printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->es solucion\n",
                               y.n, y.CI, y.BE, y.CS);
                        sol = y;
                        if ((float)sol.bact > C)
                        {
                            C = (float)sol.bact;
                        }
                    }
                    else if (!Solucion(y) && y.CS > C)
                    {
                        printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->entra en LNV\n",
                               y.n, y.CI, y.BE, y.CS);
                        insertarElementoLista(&LNV, primeroLista(LNV), y); // inserto por el principio (LIFO)
                        if (y.CI > C)
                        {
                            C = y.CI;
                        }
                    }
                    else
                    {
                        printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->no entra en LNV\n",
                               y.n, y.CI, y.BE, y.CS);
                    }
                }
            }
        }
        else
        {
            printf("Podo nodo %d\n", x.n);
        }
    }

    imprimirResumen(sol, *nNodos, nExtraidos);
    destruirLista(&LNV);
    memcpy(s, sol.tupla, sizeof(sol.tupla));
}

void AsignacionPrecisa(int B[][N], int s[], int *nNodos)
{
    // INICIALIZACIONES
    TLISTA LNV;           // Lista de nodos vivos
    NODO raiz, x, y, sol; // Nodos raíz, seleccionado (x), hijo de x (y) y solución (sol)
    float C = 0;          // Variable de poda
    int nExtraidos = 0;

    printf("---------- RESULTADOS CON ESTIMACIONES PRECISAS ----------\n");
    printf("\tNodos explorados con estimaciones precisas:\n");

    // Inicialización nodo raíz (diapositiva 79)
    raiz.bact = 0;
    raiz.nivel = -1;
    for (int i = 0; i < N; i++)
    {
        raiz.tupla[i] = -1;
        raiz.usadas[i] = 0;
    }
    CI_precisa(&raiz, B);
    CS_precisa(&raiz, B);
    BE(&raiz);
    (*nNodos)++;
    raiz.n = *nNodos;

    // Inicialización beneficio acumulado de la solución (valor menor que cualquiera)
    sol.bact = -1;

    // Inicialización variable de poda (diapositiva 86)
    C = raiz.CI;

    // Inicialización lista de nodos vivos (diapositiva 86)
    crearLista(&LNV);
    insertarElementoLista(&LNV, primeroLista(LNV), raiz);
    printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->entra en LNV\n",
           raiz.n, raiz.CI, raiz.BE, raiz.CS);

    while (!esListaVacia(LNV))
    {
        x = Seleccionar(&LNV); // Selecciona x y lo elimina de LNV
        nExtraidos++;

        if (x.CS > C)
        { // RAMIFICAMOS: GENERAMOS CADA HIJO
            printf("Ramifico nodo %d\n", x.n);
            for (int i = 0; i < N; i++)
            {
                y.nivel = x.nivel + 1;
                memcpy(y.tupla, x.tupla, sizeof(x.tupla));
                memcpy(y.usadas, x.usadas, sizeof(x.usadas));

                if (!x.usadas[i])
                {                         // NODO VÁLIDO
                    y.tupla[y.nivel] = i; // Actividad 'i' a creador 'nivel'
                    y.usadas[i] = 1;
                    y.bact = x.bact + B[y.nivel][i];

                    // Incrementar el número de nodos y almacenarlo en y.n
                    (*nNodos)++;
                    y.n = *nNodos;

                    // Calcular CI, CS y BE precisas para nodo y
                    CI_precisa(&y, B);
                    CS_precisa(&y, B);
                    BE(&y);

                    if (!Solucion(y) && y.CS >= C && y.CS == y.CI)
                    {
                        printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->solucion voraz\n",
                               y.n, y.CI, y.BE, y.CS);
                        y = _SolAsignacionVoraz(y, B, nNodos);
                        if (y.bact > sol.bact)
                        { // el nodo es mejor solución que la actual
                            sol = y;
                            if ((float)y.bact > C)
                            {
                                C = (float)y.bact;
                            }
                        }
                        continue; // terminé la búsqueda por esta rama, ya no analizo los demás hermanos
                    }

                    if (Solucion(y) && (y.bact > sol.bact))
                    {
                        printf("\t Nodo %d: CI=%.0f BE=%.1f CS=%.0f -->es solucion\n",
                               y.n, y.CI, y.BE, y.CS);
                        sol = y;
                        if ((float)sol.bact > C)
                        {
                            C = (float)sol.bact;
                        }
                    }
                    else if (!Solucion(y) && y.CS > C)
                    {
                        printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->entra en LNV\n",
                               y.n, y.CI, y.BE, y.CS);
                        insertarElementoLista(&LNV, primeroLista(LNV), y); // inserto y en LNV
                        if (y.CI > C)
                        {
                            C = y.CI;
                        }
                    }
                    else
                    {
                        printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->no entra en LNV\n",
                               y.n, y.CI, y.BE, y.CS);
                    }
                }
            }
        }
        else if (x.CS == C && x.CS == x.CI)
        { // nodo x seleccionado es solución voraz
            NODO aux = _SolAsignacionVoraz(x, B, nNodos);
            printf("\tNodo %d: CI=%.0f BE=%.1f CS=%.0f -->solucion voraz\n",
                   aux.n, aux.CI, aux.BE, aux.CS);
            if (aux.bact > sol.bact)
            {
                sol = aux;
                C = (float)sol.bact;
            }
        }
        else
        {
            printf("Podo nodo %d\n", x.n);
        }
    }

    imprimirResumen(sol, *nNodos, nExtraidos);
    destruirLista(&LNV);
    memcpy(s, sol.tupla, sizeof(sol.tupla));
}