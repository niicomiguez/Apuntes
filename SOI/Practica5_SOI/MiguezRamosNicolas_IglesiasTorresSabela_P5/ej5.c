//ASLR (Address Space Layout Randomization) aleatorizar las direcciones de memoria

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

// Variables globales: van en los segmentos .data (inicializadas) y .bss (sin inicializar),
// que el cargador coloca justo después del código del ejecutable
int global_inicializada = 42;
int global_sin_inicializar;

void *funcion_hilo(void *arg) {
    // Variable local del hilo: vive en la pila propia del hilo, que pthread_create
    // reserva con mmap, por eso aparece cerca de las bibliotecas y no de la pila de main
    int local_hilo;
    printf("Pila hilo     : %p\n", (void *)&local_hilo);
    return NULL;
}

int main(void) {
    int local_main;                          // Pila del hilo principal
    int *dinamica = malloc(sizeof(int));     // Heap (zona brk)
    pthread_t h;

    //Imprimimos las direcciones de memoria
    printf("Codigo (main) : %p\n", (void *)main);
    printf("Global .data  : %p\n", (void *)&global_inicializada);
    printf("Global .bss   : %p\n", (void *)&global_sin_inicializar);
    printf("Heap (malloc) : %p\n", (void *)dinamica);
    printf("Libc (printf) : %p\n", (void *)printf);
    printf("Pila main     : %p\n", (void *)&local_main);

    pthread_create(&h, NULL, funcion_hilo, NULL);
    pthread_join(h, NULL);

    free(dinamica);
    return 0;
}