#include "ramificacion_poda.h"

int main(void)
{
#if N == 3
    int B[N][N] = {
        {11, 17, 8},
        {9, 7, 6},
        {13, 15, 16}};
#elif N == 7
    int B[N][N] = {
        {11, 17, 8, 16, 20, 14, 9},
        {9, 7, 6, 12, 15, 18, 18},
        {13, 15, 16, 12, 16, 18, 19},
        {21, 24, 28, 17, 26, 20, 22},
        {10, 14, 12, 11, 15, 13, 16},
        {12, 20, 19, 13, 22, 17, 20},
        {7, 21, 13, 5, 34, 9, 11}};
#else
#error "N debe ser 3 o 7"
#endif

    int s[N];
    int nNodos = 0;

    AsignacionTrivial(B, s, &nNodos);

    nNodos = 0;
    AsignacionPrecisa(B, s, &nNodos);

    return 0;
}