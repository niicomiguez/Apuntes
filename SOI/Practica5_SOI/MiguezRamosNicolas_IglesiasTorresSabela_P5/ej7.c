// ej7.c - usa sin() de libm y vuelca su mapa de memoria para comparar enlace estático y dinámico
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>

int main(int argc, char *argv[]) {
    // El argumento se lee en tiempo de ejecución: si fuera una constante,
    // gcc podría calcular sin() al compilar y no llamaría a la librería
    double x = (argc > 1) ? atof(argv[1]) : 1.0;
    double y = sin(x);

    printf("PID %d: sin(%f) = %f\n", getpid(), x, y);
    printf("Direccion de main : %p\n", (void *)main);
    printf("Direccion de sin  : %p\n", (void *)sin);
    printf("Direccion de printf: %p\n", (void *)printf);

    // Volcado del mapa con open/read/write al fichero indicado (o a pantalla)
    char buf[4096];
    ssize_t n;
    int in = open("/proc/self/maps", O_RDONLY);
    int out = (argc > 2) ? open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0644) : 1;
    while ((n = read(in, buf, sizeof buf)) > 0)
        write(out, buf, n);
    close(in);
    return 0;
}
