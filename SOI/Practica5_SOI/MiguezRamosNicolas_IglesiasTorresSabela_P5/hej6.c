// hej6.c - imagen que carga el hijo con execv: imprime sus datos y vuelca su mapa
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

int global_hej6 = 7;

int main(int argc, char *argv[]) {
    setvbuf(stdout, NULL, _IONBF, 0);
    int local;

    printf("[HEJ6  %d] Soy la nueva imagen (mismo PID que el hijo)\n", getpid());
    printf("[HEJ6  %d] main=%p global=%p pila=%p\n",
           getpid(), (void *)main, (void *)&global_hej6, (void *)&local);

    // Volcado del mapa sin malloc, igual que en padre.c
    char buf[4096];
    ssize_t n;
    int in = open("/proc/self/maps", O_RDONLY);
    int out = open(argc > 1 ? argv[1] : "mapa_hej6.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    while ((n = read(in, buf, sizeof buf)) > 0)
        write(out, buf, n);
    close(in);
    close(out);
    return 0;
}
