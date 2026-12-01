#ifndef RAMIFICACION_PODA_H
#define RAMIFICACION_PODA_H

#include "lista.h"

// FUNCIONES PARA CALCULAR COTAS Y BENEFICIO
void BE(NODO *x);                     // beneficio estimado trivial-precisa
void CI_trivial(NODO *x);             // cota inferior estimación trivial (D75)
void CS_trivial(NODO *x, int maxB);   // cota superior estimación trivial (D75)
void CI_precisa(NODO *x, int B[][N]); // cota inferior estimación precisa (D76)
void CS_precisa(NODO *x, int B[][N]); // cota superior estimación precisa (D77)

// FUNCIONES NECESARIAS PARA PROCEDIMIENTO DE RyP
int Solucion(NODO x);          // determina si x es solución (D74)
NODO Seleccionar(TLISTA *LNV); // devuelve nodo según MB-LIFO y lo elimina de la lista

// PROCEDIMIENTOS PRINCIPALES
void AsignacionTrivial(int B[][N], int s[], int *nNodos);
void AsignacionPrecisa(int B[][N], int s[], int *nNodos);

#endif // RAMIFICACION_PODA_H