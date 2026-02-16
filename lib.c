#include "lib.h"

Palabra *lista_palabras = NULL;
Bloque *bloques = NULL;
Bloque *bloque_activo = NULL;
char delimitadores[64] = " \n"; // Espacio y salto de línea por defecto

// Estructura para Stop Words
typedef struct StopWord {
    char *texto;
    struct StopWord *siguiente;
} StopWord;

// --- FUNCIONES AUXILIARES ---

void imprimir_datos_alumno(void) {
    printf(COLOR_YELLOW " Clim_17 \n " COLOR_RESET);
}

void a_minusculas(char *cadena) {
    if (cadena == NULL) return;
    for (int i = 0; cadena[i] != '\0'; i++) {
        cadena[i] = tolower((unsigned char)cadena[i]);
    }
}

void limpiar_memoria(Palabra *lista) {
    Palabra *actual = lista;
    Palabra *siguiente;
    while (actual != NULL) {
        siguiente = actual->siguiente;
        free(actual->texto);
        free(actual);
        actual = siguiente;
    }
}

static Bloque* encontrar_bloque(const char *nombre) {
    Bloque *b = bloques;
    while (b) {
        if (strcmp(b->nombre, nombre) == 0) return b;
        b = b->siguiente;
    }
    return NULL;
}

Palabra* agregar_palabra(Palabra *lista, const char *texto_palabra) {
    Palabra *actual = lista;
    while (actual != NULL) {
        if (strcmp(actual->texto, texto_palabra) == 0) {
            actual->contador++;
            return lista; 
        }
        actual = actual->siguiente;
    }
    Palabra *nuevo_nodo = (Palabra*) malloc(sizeof(Palabra));
    if (nuevo_nodo == NULL) return lista;

    nuevo_nodo->texto = (char*) malloc(strlen(texto_palabra) + 1);
    if (nuevo_nodo->texto == NULL) {
        free(nuevo_nodo);
        return lista;
    }
    strcpy(nuevo_nodo->texto, texto_palabra);
    nuevo_nodo->contador = 1;
    nuevo_nodo->siguiente = lista; 
    return nuevo_nodo;
}

// --- STOP WORDS ---

static StopWord* cargar_stop_words(const char *ruta) {
    FILE *f = fopen(ruta, "r");
    if (!f) return NULL;
    StopWord *lista = NULL;
    char linea[1024];
    while (fgets(linea, sizeof(linea), f)) {
        linea[strcspn(linea, "\n")] = 0;
        char *t = strtok(linea, " \n\r\t"); 
        while (t) {
            a_minusculas(t);
            StopWord *n = (StopWord*) malloc(sizeof(StopWord));
            if (n) {
                n->texto = strdup(t); 
                n->siguiente = lista;
                lista = n;
            }
            t = strtok(NULL, " \n\r\t");
        }
    }
    fclose(f);
    return lista;
}

static int es_stop(StopWord *lista, const char *w) {
    StopWord *a = lista;
    while (a) {
        if (strcmp(a->texto, w) == 0) return 1;
        a = a->siguiente;
    }
    return 0;
}

static void liberar_stop(StopWord *lista) {
    StopWord *a = lista;
    while (a) {
        StopWord *s = a->siguiente;
        free(a->texto);
        free(a);
        a = s;
    }
}

// --- LÓGICA PRINCIPAL ---

int cargar_bloque(int usar_stop, char **archivos, int n_archivos) {
    if (n_archivos <= 0) {
        printf(COLOR_RED "Error: Debe indicar al menos un fichero.\n" COLOR_RESET);
        return -1;
    }
    const char *nombre = archivos[0];
    if (encontrar_bloque(nombre) != NULL) {
        printf(COLOR_RED "Error: Ya existe un bloque con el nombre '%s'.\n" COLOR_RESET, nombre);
        return -1;
    }

    Bloque *b = (Bloque*) malloc(sizeof(Bloque));
    if (!b) {
        printf(COLOR_RED "Error: No hay memoria.\n" COLOR_RESET);
        return -1;
    }
    strncpy(b->nombre, nombre, sizeof(b->nombre)-1);
    b->nombre[sizeof(b->nombre)-1] = '\0';
    b->lista = NULL;
    b->total_lineas = 0;
    b->total_frases = 0;
    b->siguiente = bloques;

    StopWord *sw = NULL;
    if (usar_stop) sw = cargar_stop_words("_stop_words.txt");

    // Lógica inteligente para conteo de frases (corrección JesuJa)
    int contenido_frase_actual = 0; 

    for (int i = 0; i < n_archivos; i++) {
        FILE *f = fopen(archivos[i], "r");
        if (!f) {
            printf(COLOR_RED "Error: No se pudo abrir el fichero %s\n" COLOR_RESET, archivos[i]);
            continue;
        }
        
        char linea[1024];
        while (fgets(linea, sizeof(linea), f)) {
            int tiene_contenido_linea = 0;
            
            // Analizar caracteres para frases y líneas
            for (int j = 0; linea[j] != '\0'; ++j) {
                // Si no es espacio ni salto, la línea tiene contenido
                if (!isspace((unsigned char)linea[j])) {
                    tiene_contenido_linea = 1;
                    if (linea[j] != '.') {
                        contenido_frase_actual = 1; // Hay palabras antes del punto
                    }
                }
                
                // Detección de fin de frase
                if (linea[j] == '.') {
                    if (contenido_frase_actual) {
                        b->total_frases++;
                        contenido_frase_actual = 0; // Reiniciar para próxima frase
                    }
                    // Si contenido_frase_actual es 0 (ej: "..."), no cuenta
                }
            }
            if (tiene_contenido_linea) b->total_lineas++;

            // Tokenización
            linea[strcspn(linea, "\n")] = 0;
            char *t = strtok(linea, delimitadores);
            while (t) {
                a_minusculas(t);
                if (sw && es_stop(sw, t)) {
                    t = strtok(NULL, delimitadores);
                    continue;
                }
                b->lista = agregar_palabra(b->lista, t);
                t = strtok(NULL, delimitadores);
            }
        }
        fclose(f);
    }
    if (sw) liberar_stop(sw);

    bloques = b;
    bloque_activo = b;
    lista_palabras = b->lista;
    strcpy(nombre_bloque_actual, b->nombre);

    printf(COLOR_GREEN "Bloque '%s' cargado.\n" COLOR_RESET, b->nombre);
    return 0;
}

void ver_delimitadores(void) {
    int count = 0;
    printf(COLOR_GREEN "Delimitadores: ");
    for (const char *p = delimitadores; *p; ++p) {
        if (*p == ' ') printf("{ESP}");
        else if (*p == '\n') printf("{\\n}");
        else if (*p == '\t') printf("{\\t}");
        else printf("%c", *p);
        count++;
        if (*(p + 1)) printf(" ");
    }
    printf("\nNum delimitadores: %d\n" COLOR_RESET, count);
}

int buscar_palabra(const char *p) {
    if (p == NULL || lista_palabras == NULL) return -1;
    Palabra *actual = lista_palabras;
    while (actual != NULL) {
        if (strcmp(actual->texto, p) == 0) return actual->contador;
        actual = actual->siguiente;
    }
    return -1;
}

void ver_bloques(void) {
    if (bloques == NULL) {
        printf(COLOR_GREEN "no hay bloques disponibles\n" COLOR_RESET);
        return;
    }
    Bloque *b = bloques;
    printf(COLOR_GREEN);
    while (b) {
        printf("%s\n", b->nombre);
        b = b->siguiente;
    }
    printf(COLOR_RESET);
}

int activar_bloque(const char *nombre) {
    Bloque *b = encontrar_bloque(nombre);
    if (!b) {
        printf(COLOR_RED "Error: No existe el bloque '%s'.\n" COLOR_RESET, nombre);
        return -1;
    }
    bloque_activo = b;
    lista_palabras = b->lista;
    strncpy(nombre_bloque_actual, b->nombre, sizeof(nombre_bloque_actual) - 1);
    nombre_bloque_actual[sizeof(nombre_bloque_actual) - 1] = '\0';
    return 0;
}

// --- COMANDOS ---

int procesar_comando(char *comando) {
    if (strlen(comando) == 0) return 0;

    char copia_comando[256];
    strcpy(copia_comando, comando);
    char *token = strtok(copia_comando, " ");

    if (token == NULL) return 0;

    // --- SALIR ---
    if(strcmp(token, "salir") == 0) {
        Bloque *b = bloques;
        while (b) {
            Bloque *s = b->siguiente;
            limpiar_memoria(b->lista);
            free(b);
            b = s;
        }
        bloques = NULL;
        bloque_activo = NULL;
        lista_palabras = NULL;
        printf(COLOR_GREEN "Fin...\n" COLOR_RESET);
        return 1;
    }
    // --- CARGAR ---
    else if (strcmp(token, "cargar") == 0) {
        int usar_stop = 0;
        char *args[64];
        int n = 0;
        token = strtok(NULL, " ");
        if (token != NULL && strcmp(token, "stop") == 0) {
            usar_stop = 1;
            token = strtok(NULL, " ");
        }
        while (token != NULL && n < 64) {
            args[n++] = token;
            token = strtok(NULL, " ");
        }
        if (n == 0) printf(COLOR_RED "Error: Debe indicar al menos un fichero.\n" COLOR_RESET);
        else cargar_bloque(usar_stop, args, n);
    }
    // --- DELIMITADOR ---
    else if (strcmp(token, "delimitador") == 0) {
        char *sub = strtok(NULL, " ");
        if (sub == NULL) {
             printf(COLOR_RED "Error: Comando incompleto.\n" COLOR_RESET);
        }
        else if (strcmp(sub, "ver") == 0) {
            ver_delimitadores();
        } 
        else if (strcmp(sub, "insertar") == 0) {
            // Lógica transaccional (Validar TODO antes de insertar NADA)
            char *posibles_delims[64];
            int cantidad = 0;
            int error_detectado = 0;
            
            char *t = strtok(NULL, " ");
            if (t == NULL) {
                printf(COLOR_RED "Error: Falta delimitador.\n" COLOR_RESET);
            } else {
                // Paso 1: Recolectar y Validar
                while (t && cantidad < 64) {
                    if (strlen(t) != 1) error_detectado = 1;
                    posibles_delims[cantidad++] = t;
                    t = strtok(NULL, " ");
                }

                // Paso 2: Decidir
                if (error_detectado) {
                    printf(COLOR_RED "Error: Delimitadores deben ser de 1 caracter. Operacion cancelada.\n" COLOR_RESET);
                } else {
                    for(int i=0; i<cantidad; i++) {
                        char c = posibles_delims[i][0];
                        if (strchr(delimitadores, c) == NULL) { 
                            size_t len = strlen(delimitadores);
                            if (len < sizeof(delimitadores) - 1) {
                                delimitadores[len] = c;
                                delimitadores[len + 1] = '\0';
                            }
                        }
                    }
                }
            }
        } else {
            printf(COLOR_RED "Error: Subcomando delimitador no válido.\n" COLOR_RESET);
        }
    }
    // --- VER ---
    else if (strcmp(token, "ver") == 0) {
        char *p = strtok(NULL, " ");
        if (p == NULL) {
            printf(COLOR_RED "Error: Debe indicar al menos una palabra.\n" COLOR_RESET);
        } else {
            while (p != NULL) {
                a_minusculas(p);
                int cnt = buscar_palabra(p);
                if (cnt < 0) printf(COLOR_RED "Error: La palabra '%s' no encontrada.\n" COLOR_RESET, p);
                else printf(COLOR_GREEN "%s %d\n" COLOR_RESET, p, cnt);
                p = strtok(NULL, " ");
            }
        }
    }
    // --- BLOQUES ---
    else if (strcmp(token, "bloques") == 0) ver_bloques();
    
    // --- CAMBIAR ---
    else if (strcmp(token, "cambiar") == 0) {
        token = strtok(NULL, " ");
        if (token == NULL) printf(COLOR_RED "Error: Falta nombre bloque.\n" COLOR_RESET);
        else activar_bloque(token);
    }
    // --- TOP ---
    else if (strcmp(token, "top") == 0) {
        char *nstr = strtok(NULL, " ");
        if (!nstr) {
            printf(COLOR_RED "Error: Uso 'top <N>'.\n" COLOR_RESET);
        } else {
            char *endp;
            long N = strtol(nstr, &endp, 10);
            if (*endp != '\0' || N <= 0) {
                printf(COLOR_RED "Error: N debe ser entero > 0.\n" COLOR_RESET);
            } else if (lista_palabras == NULL) {
                printf(COLOR_GREEN "No hay palabras.\n" COLOR_RESET);
            } else {
                int count = 0;
                Palabra *a = lista_palabras;
                while (a) { count++; a = a->siguiente; }
                Palabra **arr = (Palabra**) malloc(sizeof(Palabra*) * count);
                a = lista_palabras; 
                int i = 0; 
                while (a) { arr[i++] = a; a = a->siguiente; }
                
                for (int x = 0; x < count-1; ++x) {
                    for (int y = 0; y < count-1-x; ++y) {
                        if (arr[y]->contador < arr[y+1]->contador ||
                           (arr[y]->contador == arr[y+1]->contador && strcmp(arr[y]->texto, arr[y+1]->texto) > 0)) {
                            Palabra *tmp = arr[y]; arr[y] = arr[y+1]; arr[y+1] = tmp;
                        }
                    }
                }
                printf(COLOR_GREEN);
                for (int k = 0; k < count && k < (int)N; ++k) printf("%s %d\n", arr[k]->texto, arr[k]->contador);
                printf(COLOR_RESET);
                free(arr);
            }
        }
    }
    // --- LINEAS / FRASES ---
    else if (strcmp(token, "lineas") == 0) {
        if (!bloque_activo) printf(COLOR_RED "Error: No hay bloque.\n" COLOR_RESET);
        else printf(COLOR_GREEN "Lineas: %d\n" COLOR_RESET, bloque_activo->total_lineas);
    }
    else if (strcmp(token, "frases") == 0) {
        if (!bloque_activo) printf(COLOR_RED "Error: No hay bloque.\n" COLOR_RESET);
        else printf(COLOR_GREEN "Frases: %d\n" COLOR_RESET, bloque_activo->total_frases);
    }
    // --- FILTRO ---
    else if (strcmp(token, "filtro") == 0) {
        char *sub = strtok(NULL, " ");
        if (sub && strcmp(sub, "ver") == 0) {
            StopWord *sw = cargar_stop_words("_stop_words.txt");
            if (!sw) {
                printf(COLOR_GREEN "no hay 'stop words'\n" COLOR_RESET);
            } else {
                int c = 0; for (StopWord *s = sw; s; s = s->siguiente) c++;
                char **arr = (char**) malloc(sizeof(char*) * c);
                int idx = 0; for (StopWord *s = sw; s; s = s->siguiente) arr[idx++] = s->texto;
                
                for (int x = 0; x < c-1; ++x) {
                    for (int y = 0; y < c-1-x; ++y) {
                        if (strcmp(arr[y], arr[y+1]) > 0) { 
                            char *tmp = arr[y]; arr[y] = arr[y+1]; arr[y+1] = tmp; 
                        }
                    }
                }
                printf(COLOR_GREEN);
                for (int k = 0; k < c; ++k) printf("%s\n", arr[k]);
                printf(COLOR_RESET);
                free(arr);
                liberar_stop(sw);
            }
        } else {
            printf(COLOR_RED "Error: Uso 'filtro ver'\n" COLOR_RESET);
        }
    }
    else {
        printf(COLOR_RED "Error: Comando no reconocido\n" COLOR_RESET);
    }

    return 0; 
}