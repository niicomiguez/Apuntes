// Habilita las funciones POSIX como pread, pwrite y clock_gettime.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>    
#include <stdlib.h>    
#include <string.h>   
#include <unistd.h>    // fork, getpid
#include <fcntl.h>     // open 
#include <sys/wait.h>  // wait y macros para consultar el estado de los hijos
#include <time.h>      // clock_gettime y struct timespec
#include <errno.h>     // errno y EINTR
#include <limits.h>    // INT_MAX y SSIZE_MAX
#include <sys/mman.h> // mmap, munmap y constantes de proteccion/proyeccion

// Cada entero ocupa 10 bytes: 9 cifras con ceros a la izquierda y un salto de linea.
#define TAM 10
// Mayor valor que cabe en las 9 cifras.
#define MAX_VALOR 999999999L

int main(int argc, char *argv[]) {
    // Comprobamos que se reciben los tres parametros M, N y P.
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <M> <N> <P>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Convertimos y validamos los argumentos de entrada.
    int valores[3];
    for (int i = 0; i < 3; i++) {
        char *fin = NULL;
        // Reiniciamos errno para detectar errores nuevos de conversion.
        errno = 0;
        // strtol(cadena, &fin, base): convierte a long en base 10 y deja en fin el primer caracter no convertido.
        long valor = strtol(argv[i + 1], &fin, 10);
        // Rechazamos errores, caracteres sobrantes y valores que no sean enteros positivos validos.
        if (errno || fin == argv[i + 1] || *fin != '\0' ||
            valor <= 0 || valor > INT_MAX) {
            fprintf(stderr, "Los parametros deben ser enteros positivos.\n");
            return EXIT_FAILURE;
        }
        valores[i] = (int) valor;
    }
    // M: elementos del vector; N: incrementos por hijo; P: numero de hijos.
    int M = valores[0], N = valores[1], P = valores[2];
    // Calculamos N * P como long long para evitar desbordamientos de int.
    long long esperado = (long long) N * P;

    // Comprobamos que los valores caben en el formato y que el tamano del fichero no desborda.
    if (esperado > MAX_VALOR || (size_t) M > (size_t) SSIZE_MAX / TAM) {
        fprintf(stderr, "Parametros demasiado grandes.\n");
        return EXIT_FAILURE;
    }
    // size_t representa tamanos en bytes; el fichero ocupa M * TAM bytes.
    size_t tamFichero = (size_t) M * TAM;
    char *vector = NULL;
    // Guarda los instantes de inicio y fin en segundos y nanosegundos.
    struct timespec inicio, fin;
    // Contamos los hijos creados, registramos errores y si existe una proyeccion.
    int creados = 0, error = 0, proyectado = 0;
    long long suma = 0; // Suma final de los valores del vector.

    // open(nombre, opciones, permisos): abre para leer y escribir, crea o vacia el fichero con permisos 0644.
    int fd = open("vector.txt", O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
        perror("open"); // Muestra el mensaje asociado al error del sistema.
        return EXIT_FAILURE;
    }

    // Reservamos un buffer de tamFichero bytes para inicializar el vector.
    vector = malloc(tamFichero);
    if (vector == NULL) {
        perror("malloc");
        error = 1;
        goto finalizar;
    }
    // memcpy(destino, origen, bytes): inicializamos cada registro con 9 ceros y un salto de linea.
    for (int i = 0; i < M; i++)
        memcpy(vector + (size_t) i * TAM, "000000000\n", TAM);

    // pwrite(fd, origen, bytes, offset): escribe el vector desde el byte 0 sin mover el desplazamiento del descriptor.
    if (pwrite(fd, vector, tamFichero, 0) != (ssize_t) tamFichero) {
        fprintf(stderr, "Error o escritura incompleta al inicializar.\n");
        error = 1;
        goto finalizar;
    }
    // Liberamos el buffer temporal porque el fichero ya esta inicializado.
    free(vector);
    vector = NULL;

    // mmap(direccion, longitud, proteccion, tipo, fd, offset): NULL deja elegir direccion a Linux, PROT_READ|PROT_WRITE permite leer/escribir y MAP_SHARED comparte los cambios desde el byte 0.
    vector = mmap(NULL, tamFichero, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (vector == MAP_FAILED) {
        perror("mmap");
        vector = NULL;
        error = 1;
        goto finalizar;
    }
    // Indicamos que el vector procede de mmap y se debe liberar con munmap.
    proyectado = 1;
    // Iniciamos el cronometro monotono, independiente de cambios en la hora del sistema.
    if (clock_gettime(CLOCK_MONOTONIC, &inicio) == -1) {
        perror("clock_gettime");
        error = 1;
        goto finalizar;
    }

    // El padre crea P hijos trabajadores.
    for (int i = 0; i < P; i++) {
        // fork devuelve 0 en el hijo, su PID en el padre y -1 si falla.
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            error = 1;
            break;
        }
        if (pid == 0) {
            // Inicializamos el generador aleatorio de cada hijo con su propio PID.
            srand((unsigned int) getpid());
            // Buffer privado del hijo con un byte extra para el terminador de cadena.
            char registro[TAM + 1];
            registro[TAM] = '\0';

            // Cada hijo realiza N incrementos sin exclusion mutua para observar las carreras.
            for (int j = 0; j < N; j++) {
                // Elegimos una posicion entre 0 y M-1.
                int posicion = rand() % M;
                // Calculamos el byte inicial del registro elegido (posicion * TAM).
                size_t desplazamiento = (size_t) posicion * TAM;
                // memcpy(destino, origen, bytes): copiamos el registro de la memoria compartida al buffer local.
                memcpy(registro, vector + desplazamiento, TAM);
                // Convertimos el texto a long decimal; NULL indica que no necesitamos el puntero final.
                long valor = strtol(registro, NULL, 10);
                // Comprobamos que el incremento sigue cabiendo en las 9 cifras.
                if (valor < 0 || valor >= MAX_VALOR) {
                    fprintf(stderr, "Valor fuera del formato admitido.\n");
                    _exit(EXIT_FAILURE);
                }
                // snprintf(destino, capacidad, formato, valor): %09ld rellena con ceros hasta 9 cifras.
                snprintf(registro, sizeof(registro), "%09ld\n", valor + 1);
                // Escribimos en memoria compartida sin pwrite; pueden producirse carreras entre hijos.
                memcpy(vector + desplazamiento, registro, TAM);
            }
            // munmap(direccion, longitud): elimina la proyeccion de este proceso sin borrar el fichero.
            if (munmap(vector, tamFichero) == -1) {
                perror("munmap");
                _exit(EXIT_FAILURE);
            }
            if (close(fd) == -1) {
                perror("close");
                _exit(EXIT_FAILURE);
            }
            // Terminamos el hijo para que no siga ejecutando el codigo del padre.
            _exit(EXIT_SUCCESS);
        }
        // Solo el padre llega aqui y cuenta el hijo creado.
        creados++;
    }

    // El padre espera a todos los hijos creados, incluso si algun fork ha fallado.
    for (int i = 0; i < creados; i++) {
        int estado;
        pid_t terminado;
        // wait(&estado) recoge un hijo terminado; repetimos la llamada si una senal la interrumpe (EINTR).
        do {
            terminado = wait(&estado);
        } while (terminado == -1 && errno == EINTR);
        if (terminado == -1) {
            perror("wait");
            error = 1;
            break;
        }
        // Comprobamos que el hijo termino normalmente y con codigo de salida correcto.
        if (!WIFEXITED(estado) || WEXITSTATUS(estado) != EXIT_SUCCESS)
            error = 1;
    }
    // Registramos el tiempo final tras esperar a los hijos.
    if (clock_gettime(CLOCK_MONOTONIC, &fin) == -1) {
        perror("clock_gettime");
        error = 1;
    }
    if (error) goto finalizar;

    // Sumamos los valores del vector final y los comparamos con N * P.
    char registroFinal[TAM + 1];
    registroFinal[TAM] = '\0';
    for (int i = 0; i < M; i++) {
        memcpy(registroFinal, vector + (size_t) i * TAM, TAM);
        suma += strtol(registroFinal, NULL, 10);
    }

    // Calculamos el tiempo en segundos, convirtiendo los nanosegundos a segundos.
    double tiempo = (fin.tv_sec - inicio.tv_sec) +
                    (fin.tv_nsec - inicio.tv_nsec) / 1000000000.0;
    // Mostramos los parametros, tiempo y diferencia entre incrementos esperados y obtenidos.
    printf("M=%d N=%d P=%d\n", M, N, P);
    printf("Tiempo: %.9f s\n", tiempo);
    printf("Incrementos esperados: %lld\n", esperado);
    printf("Incrementos obtenidos: %lld\n", suma);
    printf("Diferencia (esperados - obtenidos): %lld\n", esperado - suma);
    printf("Todos los incrementos correctos: %s\n", suma == esperado ? "SI" : "NO");

// Punto de limpieza al que saltamos con goto si hay un error, para no repetir codigo.
finalizar:
    // Liberamos con munmap si hay proyeccion, o con free si solo hay memoria reservada con malloc.
    if (proyectado) {
        if (munmap(vector, tamFichero) == -1) {
            perror("munmap");
            error = 1;
        }
    } else {
        free(vector);
    }
    if (close(fd) == -1) {
        perror("close");
        error = 1;
    }
    // Devolvemos fallo solo si hubo un error de ejecucion, no si se detectaron carreras.
    return error ? EXIT_FAILURE : EXIT_SUCCESS;
}
