// pej6.c - fork + malloc en el hijo + execv, volcando /proc/self/maps en cada fase
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/stat.h>

// Copia /proc/self/maps a un fichero usando solo open/read/write.
// No se usa fopen/fprintf porque reservan buffers con malloc y
// contaminarían el mapa que queremos observar.
static void volcar_mapa(const char *destino) {
    char buf[4096];
    ssize_t n;
    int in = open("/proc/self/maps", O_RDONLY);
    int out = open(destino, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (in < 0 || out < 0) { perror("open"); exit(1); }
    while ((n = read(in, buf, sizeof buf)) > 0)
        write(out, buf, n);
    close(in);
    close(out);
}

int main(void) {
    // stdout sin buffer: así printf no hace malloc de su buffer interno
    setvbuf(stdout, NULL, _IONBF, 0);
    mkdir("mapas", 0755);

    // Dos tuberías para sincronizar: el hijo avisa cuando ha hecho el malloc
    // y el padre le responde cuando ya ha volcado su propio mapa
    int hijo_a_padre[2], padre_a_hijo[2];
    char token;
    if (pipe(hijo_a_padre) < 0 || pipe(padre_a_hijo) < 0) { perror("pipe"); return 1; }

    printf("[PADRE %d] Volcando mapa antes del fork\n", getpid());
    volcar_mapa("mapas/1_padre_antes.txt");

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }

    if (pid == 0) {
        // PROCESO HIJO
        close(hijo_a_padre[0]);
        close(padre_a_hijo[1]);

        printf("[HIJO  %d] Volcando mapa antes del malloc\n", getpid());
        volcar_mapa("mapas/2_hijo_antes_malloc.txt");

        // Reserva pequeña: glibc la sirve ampliando el heap clásico con brk()
        char *pequeno = malloc(1000);
        // Reserva grande: supera M_MMAP_THRESHOLD (128 KiB por defecto),
        // glibc la sirve con un mmap anónimo independiente
        char *grande = malloc(4 * 1024 * 1024);
        if (!pequeno || !grande) { perror("malloc"); exit(1); }

        // Se escribe en la memoria para que las páginas se asignen físicamente
        memset(pequeno, 'A', 1000);
        memset(grande, 'B', 4 * 1024 * 1024);

        printf("[HIJO  %d] malloc(1000)    -> %p (heap brk)\n", getpid(), (void *)pequeno);
        printf("[HIJO  %d] malloc(4 MiB)   -> %p (mmap anonimo)\n", getpid(), (void *)grande);
        volcar_mapa("mapas/3_hijo_despues_malloc.txt");

        // Avisar al padre y esperar a que vuelque su mapa
        write(hijo_a_padre[1], "x", 1);
        read(padre_a_hijo[0], &token, 1);

        printf("[HIJO  %d] Llamando a execv(\"./hej6\")\n", getpid());
        char *args[] = { "hej6", "mapas/5_hijo_tras_execv.txt", NULL };
        execv("./hej6", args);

        // Solo se llega aquí si execv falla: si tiene éxito no retorna nunca
        perror("execv");
        exit(1);
    }

    //PROCESO PADRE 
    close(hijo_a_padre[1]);
    close(padre_a_hijo[0]);

    read(hijo_a_padre[0], &token, 1);
    printf("[PADRE %d] El hijo ya hizo malloc; volcando mapa del padre\n", getpid());
    volcar_mapa("mapas/4_padre_despues_malloc_hijo.txt");
    write(padre_a_hijo[1], "x", 1);

    int estado;
    waitpid(pid, &estado, 0);
    printf("[PADRE %d] Hijo %d terminado con codigo %d\n", getpid(), pid, WEXITSTATUS(estado));
    return 0;
}
