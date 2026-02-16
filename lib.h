#ifndef LIB_H
#define LIB_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Definición de Colores
#define COLOR_RED     "\x1b[31m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_YELLOW  "\x1b[33m"
#define COLOR_CYAN    "\x1b[36m"
#define COLOR_WHITE   "\x1b[37m"
#define COLOR_RESET   "\x1b[0m"

// Variables Globales
extern char delimitadores[64];
extern char nombre_bloque_actual[100];

// Estructuras de Datos
typedef struct Palabra {
    char *texto;
    int contador;
    struct Palabra *siguiente;
} Palabra;

typedef struct Bloque {
    char nombre[128];
    Palabra *lista;
    int total_lineas;
    int total_frases;
    struct Bloque *siguiente;
} Bloque;

// Punteros globales
extern Palabra *lista_palabras;
extern Bloque *bloques;
extern Bloque *bloque_activo;

// --- Prototipos de Funciones ---

void imprimir_datos_alumno(void);
int procesar_comando(char *comando);
void limpiar_memoria(Palabra *lista);
Palabra* agregar_palabra(Palabra *lista, const char *texto_palabra);
int cargar_bloque(int usar_stop, char **archivos, int n_archivos);
int activar_bloque(const char *nombre);
void ver_delimitadores(void);
void ver_bloques(void);
int buscar_palabra(const char *p);

#endif