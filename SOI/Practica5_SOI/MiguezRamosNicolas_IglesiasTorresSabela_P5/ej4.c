// Compilar:  gcc -Wall -O0 apartado4.c -o apartado4
// Compilar:  gcc -Wall -O0 apartado4.c -o apartado4
// Ejecutar:  ./apartado4            (bloque de 100 MiB, sin pausas)
//            ./apartado4 200        (bloque de 200 MiB)
//            ./apartado4 100 -p     (pausa en cada paso para mirar desde
//                                    otra terminal: cat /proc/PID/status)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

//VmSize es el tamaño virtual total (Reservado)
//VmRSS paginas del proceso que tienen un marco en RAM (usado)
//VmData parte de VmSize que corresponde a datos del programa (Reservado)

//malloc reserva memoria virtual no física

//valores que nos interesan
typedef struct {
    long vmsize;
    long vmrss;
    long vmdata;
} Mem;

//definimos las funciones y variables estáticas para solo poder acceder desde este fichero
static int pausar = 0;

// Lee /proc/self/status y extrae VmSize, VmRSS y VmData.
// Cada linea tiene la forma "VmRSS:\t    1676 kB", asi que basta con
// comparar el prefijo y leer el numero que va tras los dos puntos.

static Mem leer_status(void) {
    Mem m = { -1, -1, -1 };
    char linea[256];
    FILE *f = fopen("/proc/self/status", "r");
    if (f == NULL) {
        perror("fopen /proc/self/status");
        exit(1);
    }
    while (fgets(linea, sizeof linea, f) != NULL) {
        if (strncmp(linea, "VmSize:", 7) == 0)
            sscanf(linea + 7, "%ld", &m.vmsize);
        else if (strncmp(linea, "VmRSS:", 6) == 0)
            sscanf(linea + 6, "%ld", &m.vmrss);
        else if (strncmp(linea, "VmData:", 7) == 0)
            sscanf(linea + 7, "%ld", &m.vmdata);
    }
    fclose(f);
    return m;
}
// Muestra los tres valores y, si se pasa el estado anterior, la diferencia
static Mem registrar(const char *etiqueta, const Mem *antes){
    Mem m = leer_status();
    printf("%-38s VmSize=%8ld kB  VmRSS=%8ld kB  VmData=%8ld kB\n",
           etiqueta, m.vmsize, m.vmrss, m.vmdata);
    if (antes != NULL)
        printf("%-38s   dif=%+8ld kB    dif=%+8ld kB     dif=%+8ld kB\n", "",
               m.vmsize - antes->vmsize, m.vmrss - antes->vmrss,
               m.vmdata - antes->vmdata);
    if (pausar) {
        printf("   [PID %d] Pulsa Enter para continuar...", getpid());
        fflush(stdout); //borrar lo guardado en el buffer de la terminal
        getchar();
    }
    return m;
}

// Prueba A: malloc y despues memset de todo el bloque
static void prueba_memset(size_t n) {
    printf("\n===== PRUEBA A: malloc + memset de %zu MiB =====\n", n >> 20);
    Mem m0 = registrar("antes de malloc", NULL);

    char *c = malloc(n);
    if (c == NULL) {
        perror("malloc");
        exit(1);
    }
    printf("   bloque en %p .. %p\n", (void *)c, (void *)(c + n)); //casting para tratar a c como a un void* porque %p es lo que exige
    Mem m1 = registrar("despues de malloc", &m0);

    memset(c, 'A', n);
    registrar("despues de memset", &m1);

    // Se lee un byte para que el compilador no considere el memset
    // como escritura inutil y lo elimine al optimizar
    printf("   comprobacion: c[n-1] = %c\n", c[n - 1]);
    free(c);
    registrar("despues de free", &m0);
}


// Prueba B: malloc y despues escribir solo el primer byte de una de cada 5 paginas
static void prueba_una_de_cada_5(size_t n, long pagina) {
    printf("\n===== PRUEBA B: malloc + 1er byte de 1 de cada 5 paginas =====\n");
    Mem m0 = registrar("antes de malloc", NULL);

    // volatile obliga al compilador a realizar cada escritura en memoria
    volatile char *c = malloc(n);
    if (c == NULL) {
        perror("malloc");
        exit(1);
    }
    printf("   bloque en %p .. %p\n", (void *)c, (void *)(c + n));
    Mem m1 = registrar("despues de malloc", &m0);

    size_t paginas_totales = n / (size_t)pagina;
    size_t tocadas = 0;
    for (size_t i = 0; i < n; i += 5 * (size_t)pagina) {
        c[i] = 'B';
        tocadas++;
    }
    Mem m2 = registrar("despues de escribir 1 de cada 5", &m1);

    printf("   paginas del bloque: %zu, paginas escritas: %zu\n",
           paginas_totales, tocadas);
    printf("   aumento esperado de VmRSS: %zu x %ld B = %zu kB (medido: %ld kB)\n",
           tocadas, pagina, tocadas * (size_t)pagina / 1024,
           m2.vmrss - m1.vmrss);

    free((void *)c);
    registrar("despues de free", &m0);
}

int main(int argc, char *argv[]){
    size_t mib = 100;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0)
            pausar = 1;
        else
            mib = (size_t)atol(argv[i]);
    }
    // es lo mismo que size_t n = mib * 1024 * 1024;
    size_t n = mib << 20; //multiplica por 2^20 para desplazar 20 bits a la izda 

    // Lo mismo que muestra la orden "getconf PAGESIZE"
    long pagina = sysconf(_SC_PAGESIZE);
    printf("PID = %d\n", getpid());
    printf("Tamano de pagina (sysconf / getconf PAGESIZE) = %ld bytes\n", pagina);
    printf("Tamano del bloque = %zu MiB = %zu paginas\n", mib, n / (size_t)pagina);

    prueba_memset(n);
    prueba_una_de_cada_5(n, pagina);
    return 0;
}