#include <stdlib.h>
#include <stdio.h>
#include <limits.h>

#define INFINITO INT_MAX /* de <limits.h> */
#define PESO_MAX 1000

typedef int ** matriz;
typedef struct nodo { /* nodo de una lista de adyacencia */
int vertice;
int peso;
struct nodo *sig;
} nodo;

typedef nodo ** listas; /* listas[v]: adyacentes de v */
typedef struct {
int u, v, peso;
} arista;

typedef struct {
int ultimo; /* -1 si el montículo está vacío */
int tamMax;
arista *vector;
} monticulo;

void inicializarMonticulo(monticulo *m, int tamMax) { /* vacío */
m->ultimo = -1;
m->tamMax = tamMax;
m->vector = malloc(tamMax*sizeof(arista));
}

void liberarMonticulo(monticulo *m) {
free(m->vector);
m->vector = NULL;
m->ultimo = -1;
}

int monticuloVacio(monticulo *m) {
return m->ultimo == -1;
}

static void intercambiar(arista *a, arista *b) {
arista tmp = *a;
*a = *b;
*b = tmp;
}

static void flotar(monticulo *m, int i) {
while (i > 0 && m->vector[(i-1)/2].peso > m->vector[i].peso) {
intercambiar(&m->vector[(i-1)/2], &m->vector[i]);
i = (i-1)/2;
}
}

static void hundir(monticulo *m, int i) {
    int hijoIzq, hijoDer, menor;
    do {
        hijoIzq = 2 * i + 1;
        hijoDer = 2 * i + 2;
        menor = i;

        if (hijoIzq <= m->ultimo && m->vector[hijoIzq].peso < m->vector[menor].peso) {
            menor = hijoIzq;
        }
        if (hijoDer <= m->ultimo && m->vector[hijoDer].peso < m->vector[menor].peso) {
            menor = hijoDer;
        }
        if (menor != i) {
            intercambiar(&m->vector[i], &m->vector[menor]);
            i = menor;
        } else {
            break;
        }
    } while (1);
}

void insertar(arista x, monticulo *m) {
if (m->ultimo == m->tamMax-1) {
fprintf(stderr, "Error: montículo lleno\n");
exit(EXIT_FAILURE);
}
m->ultimo++;
m->vector[m->ultimo] = x;
flotar(m, m->ultimo);
}

arista eliminarMin(monticulo *m) {
arista x;
if (monticuloVacio(m)) {
fprintf(stderr, "Error: montículo vacío\n");
exit(EXIT_FAILURE);
}
x = m->vector[0];
m->vector[0] = m->vector[m->ultimo];
m->ultimo--;
if (m->ultimo >= 0)
hundir(m, 0);
return x;
}

void primListas(listas l, int n, int numAristas, arista arbol[]) {
    monticulo M;
    int *enB = malloc(n * sizeof(int));
    int i, numAristasArbol = 0;
    nodo *aux;
    arista a, nueva;

    inicializarMonticulo(&M, numAristas);

    for (i = 1; i < n; i++) {
        enB[i] = 0;
    }
    enB[0] = 1; // B := {0}

    for (aux = l[0]; aux != NULL; aux = aux->sig) {
        a.u = 0;
        a.v = aux->vertice;
        a.peso = aux->peso;
        insertar(a, &M);
    }

    while (numAristasArbol < n - 1) { // bucle voraz
        a = eliminarMin(&M); // a = (u, v, peso)
        if (!enB[a.v]) {
            enB[a.v] = 1; // añadir v a B
            arbol[numAristasArbol++] = a; // T := T ∪ {a}
            for (aux = l[a.v]; aux != NULL; aux = aux->sig) {
                if (!enB[aux->vertice]) {
                    nueva.u = a.v;
                    nueva.v = aux->vertice;
                    nueva.peso = aux->peso;
                    insertar(nueva, &M);
                }
            }
        }
    }

    free(enB);
    liberarMonticulo(&M);
}

//..

listas matrizAListas(matriz m, int n) {
    int i, j;
    nodo *nuevo;
    listas l = malloc(n * sizeof(nodo *));
    if (l == NULL) return NULL;

    for (i = 0; i < n; i++) {
        l[i] = NULL;
        for (j = 0; j < n; j++) {
            if (i != j && m[i][j] != INFINITO) {
                nuevo = malloc(sizeof(nodo));
                nuevo->vertice = j;
                nuevo->peso = m[i][j];
                nuevo->sig = l[i];
                l[i] = nuevo;
            }
        }
    }
    return l;
}

void liberarListas(listas l, int n) {
    int i;
    nodo *aux, *borrar;
    for (i = 0; i < n; i++) {
        aux = l[i];
        while (aux != NULL) {
            borrar = aux;
            aux = aux->sig;
            free(borrar);
        }
    }
    free(l);
}

//


matriz crearMatriz(int n) {
int i;
matriz aux;
if ((aux = malloc(n*sizeof(int *))) == NULL)
return NULL;
for (i=0; i<n; i++)
if ((aux[i] = malloc(n*sizeof(int))) == NULL)
return NULL;
return aux;
}

void liberarMatriz(matriz m, int n) {
int i;
for (i=0; i<n; i++)
free(m[i]);
free(m);
}

/* Matriz de adyacencia de un grafo dado por su lista de aristas {u, v, peso} */
void iniMatrizAristas(matriz m, int n, int numAristas, int aristas[][3]) {
int i, j;
for (i=0; i<n; i++)
for (j=0; j<n; j++)
m[i][j] = (i == j) ? 0 : INFINITO;
for (i=0; i<numAristas; i++)
m[aristas[i][0]][aristas[i][1]] = m[aristas[i][1]][aristas[i][0]] =
aristas[i][2];
}

/* Grafo completo con pesos en [1..PESO_MAX]. Devuelve el nº de aristas */
int iniGrafoDenso(matriz m, int n) {
int i, j;
for (i=0; i<n; i++) {
m[i][i] = 0;
for (j=i+1; j<n; j++)
m[i][j] = m[j][i] = rand() % PESO_MAX + 1;
}
return n*(n-1)/2;
}

/* Grafo conexo con k*n aristas: un árbol aleatorio más aristas
aleatorias. Devuelve el número de aristas */
int iniGrafoDisperso(matriz m, int n, int k) {
int i, j, u, v, numAristas = 0, maxAristas = n*(n-1)/2;
for (i=0; i<n; i++)
for (j=0; j<n; j++)
m[i][j] = (i == j) ? 0 : INFINITO;
for (v=1; v<n; v++) {
u = rand() % v;
m[u][v] = m[v][u] = rand() % PESO_MAX + 1;
numAristas++;
}
if (k*n < maxAristas)
maxAristas = k*n;
while (numAristas < maxAristas) {
u = rand() % n;
v = rand() % n;
if (u != v && m[u][v] == INFINITO) {
m[u][v] = m[v][u] = rand() % PESO_MAX + 1;
numAristas++;
}
}
return numAristas;
}

void imprimirArbol(arista arbol[], int n) {
    int i, pesoTotal = 0;
    for (i = 0; i < n - 1; i++) {
        printf("(%d,%d,%d) ", arbol[i].u, arbol[i].v, arbol[i].peso);
        pesoTotal += arbol[i].peso;
    }
    printf("\npeso: %d\n\n", pesoTotal);
}

void testEjemplos() {
    int n1 = 7, m1 = 12;
    int e1[12][3] = {
        {0,1,1}, {1,2,2}, {3,4,3}, {5,6,3}, {0,3,4}, {1,4,4},
        {3,6,4}, {2,4,5}, {1,3,6}, {2,5,6}, {4,6,7}, {4,5,8}
    };

    int n2 = 5, m2 = 10;
    int e2[10][3] = {
        {0,1,1}, {1,2,2}, {3,4,3}, {0,3,4}, {1,4,5},
        {2,4,5}, {1,3,6}, {0,4,7}, {0,2,8}, {2,3,9}
    };

    matriz mat1 = crearMatriz(n1);
    iniMatrizAristas(mat1, n1, m1, e1);
    listas l1 = matrizAListas(mat1, n1);
    arista arbol1[n1 - 1];
    primListas(l1, n1, m1, arbol1);
    printf("Ejemplo 1\nPrim con listas y montículo:\n");
    imprimirArbol(arbol1, n1);
    liberarListas(l1, n1);
    liberarMatriz(mat1, n1);

    matriz mat2 = crearMatriz(n2);
    iniMatrizAristas(mat2, n2, m2, e2);
    listas l2 = matrizAListas(mat2, n2);
    arista arbol2[n2 - 1];
    primListas(l2, n2, m2, arbol2);
    printf("Ejemplo 2\nPrim con listas y montículo:\n");
    imprimirArbol(arbol2, n2);
    liberarListas(l2, n2);
    liberarMatriz(mat2, n2);
}

int main() {
    testEjemplos();
    return 0;
}