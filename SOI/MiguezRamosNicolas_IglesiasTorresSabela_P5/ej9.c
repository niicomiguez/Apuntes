// ej9.c - direcciones para consultar con LeerPagemap.py (/proc/PID/pagemap)
// Compilar:  gcc -Wall -O0 ej9.c -o ej9
// Ejecutar:  ./ej9
// En cada pausa, desde otra terminal:
//            sudo python3 LeerPagemap.py PID DIRECCION

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>

// Variables globales: .data (inicializada) y .bss (sin inicializar)
int global_inicializada = 42;
int global_sin_inicializar;

// Espera a que el usuario pulse Enter para poder consultar pagemap
static void pausa(const char *msg) {
    printf("\n>>> %s\n>>> Pulsa Enter para continuar...", msg);
    fflush(stdout);
    getchar();
}

int main(void) {
    long pagina = sysconf(_SC_PAGESIZE);
    int local = 7;

    // Region anonima de 4 paginas creada directamente con mmap para que
    // cada pagina empiece en una direccion alineada y sea facil de consultar
    volatile char *zona = mmap(NULL, 4 * pagina, PROT_READ | PROT_WRITE,
                               MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (zona == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    // Bloque pequeno del heap, escrito para que tenga marco fisico
    char *heap = malloc(100);
    if (heap == NULL) {
        perror("malloc");
        return 1;
    }
    memset(heap, 'H', 100);

    printf("PID = %d   (pagina de %ld bytes)\n", getpid(), pagina);
    printf("Codigo main           : %p\n", (void *)main);
    printf("Libc printf           : %p\n", (void *)printf);
    printf("Global .data          : %p\n", (void *)&global_inicializada);
    printf("Global .bss           : %p\n", (void *)&global_sin_inicializar);
    printf("Heap (malloc escrito) : %p\n", (void *)heap);
    printf("Pila (local)          : %p\n", (void *)&local);
    printf("mmap pagina 0         : %p\n", (void *)(zona + 0 * pagina));
    printf("mmap pagina 1         : %p\n", (void *)(zona + 1 * pagina));
    printf("mmap pagina 2         : %p\n", (void *)(zona + 2 * pagina));
    printf("mmap pagina 3         : %p\n", (void *)(zona + 3 * pagina));

    pausa("FASE 1: nada tocado en las 4 paginas de mmap. Consulta todas las direcciones");

    // Pagina 0: no se toca nunca
    // Paginas 1 y 2: solo se leen
    // Pagina 3: se escribe
    char leido = zona[1 * pagina] + zona[2 * pagina];
    zona[3 * pagina] = 'X';
    printf("leido = %d (las paginas anonimas nuevas valen 0)\n", leido);

    pausa("FASE 2: pagina 1 y 2 leidas, pagina 3 escrita. Consulta las 4 paginas de mmap");

    // Tuberias para que el padre controle cuando escribe el hijo y cuando termina
    int p_a_h[2], h_a_p[2];
    char t;
    if (pipe(p_a_h) < 0 || pipe(h_a_p) < 0) {
        perror("pipe");
        return 1;
    }

    // Vaciar el buffer de stdout antes de fork para que no se duplique
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        // HIJO: espera la orden del padre, escribe en la global y en la
        // pagina 3, avisa y espera a la orden de terminar
        close(p_a_h[1]);
        close(h_a_p[0]);
        read(p_a_h[0], &t, 1);
        global_inicializada = 1000;
        zona[3 * pagina] = 'Y';
        printf("[HIJO %d] He escrito en la global y en la pagina 3 de mmap\n", getpid());
        fflush(stdout);
        write(h_a_p[1], "x", 1);
        read(p_a_h[0], &t, 1);
        _exit(0);
    }

    // PADRE
    close(p_a_h[0]);
    close(h_a_p[1]);
    printf("[PADRE %d] Hijo creado con PID %d\n", getpid(), pid);
    pausa("FASE 3: tras fork, sin escrituras. Consulta la global .data y la pagina 3 en AMBOS PID");

    write(p_a_h[1], "x", 1);
    read(h_a_p[0], &t, 1);
    pausa("FASE 4: el hijo ha escrito. Consulta otra vez la global .data y la pagina 3 en AMBOS PID");

    write(p_a_h[1], "x", 1);
    waitpid(pid, NULL, 0);
    munmap((void *)zona, 4 * pagina);
    free(heap);
    return 0;
}