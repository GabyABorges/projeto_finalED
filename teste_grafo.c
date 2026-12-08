/* Teste do grafo sozinho, sem hash: usa os índices diretamente.
   Reproduz o entrada1.txt do enunciado. */
#include <stdio.h>
#include "grafo.h"

enum { CAMPINAS, JUNDIAI, SAO_PAULO, SANTOS, SOROCABA,
       PIRACICABA, LIMEIRA, UBATUBA, PARATY };

int main(void)
{
    static const char *nomes[] = { "Campinas", "Jundiai", "Sao_Paulo", "Santos",
        "Sorocaba", "Piracicaba", "Limeira", "Ubatuba", "Paraty" };
    static const int e[][3] = {
        {CAMPINAS, JUNDIAI, 40}, {JUNDIAI, SAO_PAULO, 60},
        {CAMPINAS, SAO_PAULO, 105}, {SAO_PAULO, SANTOS, 75},
        {SAO_PAULO, SOROCABA, 100}, {CAMPINAS, SOROCABA, 85},
        {CAMPINAS, PIRACICABA, 70}, {PIRACICABA, LIMEIRA, 35},
        {CAMPINAS, LIMEIRA, 55}, {UBATUBA, PARATY, 75} };
    Grafo g;
    int i;

    grafo_inicia(&g);
    for (i = 0; i < 9; i++)
        grafo_adiciona_cidade(&g, nomes[i]);
    for (i = 0; i < 10; i++)
        grafo_adiciona_estrada(&g, e[i][0], e[i][1], e[i][2]);

    printf("> VIZINHOS Campinas\n");
    grafo_vizinhos(&g, CAMPINAS);
    printf("> ALCANCE Santos\n");
    grafo_alcance(&g, SANTOS);
    printf("> REGIOES\n");
    grafo_regioes(&g);
    grafo_destroi(&g);
    return 0;
}
