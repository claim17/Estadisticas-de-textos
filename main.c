#include "lib.h"

// Variable global para el prompt
char nombre_bloque_actual[100] = ""; 

int main(void) {
    char comando[256]; 
    int salir = 0;

    // 1. Imprimir datos del alumno en AMARILLO
    imprimir_datos_alumno();

    // 2. Bucle principal (CLI)
    while (!salir) {
        // Mostrar Prompt
        printf(COLOR_WHITE); 
        if (strlen(nombre_bloque_actual) > 0) {
            printf(":[%s]>> ", nombre_bloque_actual);
        } else {
            printf(":>> "); 
        }
        printf(COLOR_RESET);

        // 3. Leer comando
        if (fgets(comando, sizeof(comando), stdin) == NULL) {
            break; 
        }
        
        // Eliminar salto de línea
        comando[strcspn(comando, "\n")] = 0;

        // 4. Analizar comando
        salir = procesar_comando(comando);
    }

    return 0;
}