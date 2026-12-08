#include <stdio.h>
#include "hash.h"

/* Teste da hash sozinha, com as cidades do mapa de Uberlandia (entrada2.txt).
   Confere posicoes, colisoes (encadeamento), duplicata e busca de nome inexistente. */

static int falhas = 0;

static void confere(const char *descricao, int obtido, int esperado) {
    int ok = (obtido == esperado);
    printf("%s %-46s obtido %2d, esperado %2d\n", ok ? "[ok]   " : "[FALHA]", descricao, obtido, esperado);
    if (!ok) falhas++;
}

int main(void) {
    const char *cidades[] = {"Uberlandia", "Araguari", "Indianopolis", "Nova_Ponte",
                             "Tupaciguara", "Uberaba", "Monte_Carmelo", "Ituiutaba",
                             "Catalao", "Itumbiara", "Sacramento", "Araxa",
                             "Patrocinio", "Patos_de_Minas", "Carmo_do_Paranaiba",
                             "Lagoa_Formosa"};
    int n = 16, i;
    TabelaHash *h = hash_criar();

    /* cada cidade recebe como indice a ordem em que foi cadastrada */
    for (i = 0; i < n; i++)
        confere(cidades[i], hash_inserir(h, cidades[i], i), 1);

    printf("\nPosicoes (djb2 %% 53)\n");
    confere("Uberlandia", hash_posicao("Uberlandia"), 36);
    confere("Araguari", hash_posicao("Araguari"), 15);

    printf("\nColisoes: duas cidades na mesma posicao, as duas devem ser achadas\n");
    confere("posicao de Ituiutaba", hash_posicao("Ituiutaba"), 21);
    confere("posicao de Tupaciguara", hash_posicao("Tupaciguara"), 21);
    confere("buscar Ituiutaba (indice 7)", hash_buscar(h, "Ituiutaba"), 7);
    confere("buscar Tupaciguara (indice 4)", hash_buscar(h, "Tupaciguara"), 4);
    confere("posicao de Uberaba", hash_posicao("Uberaba"), 33);
    confere("posicao de Araxa", hash_posicao("Araxa"), 33);
    confere("buscar Uberaba (indice 5)", hash_buscar(h, "Uberaba"), 5);
    confere("buscar Araxa (indice 11)", hash_buscar(h, "Araxa"), 11);

    printf("\nBusca de todas as cidades\n");
    for (i = 0; i < n; i++)
        confere(cidades[i], hash_buscar(h, cidades[i]), i);

    printf("\nCasos de erro\n");
    confere("inserir Uberlandia de novo (duplicada)", hash_inserir(h, "Uberlandia", 99), 0);
    confere("indice de Uberlandia continua 0", hash_buscar(h, "Uberlandia"), 0);
    confere("buscar Goiania (nao cadastrada)", hash_buscar(h, "Goiania"), -1);

    hash_destruir(&h);
    confere("tabela destruida (ponteiro NULL)", h == NULL, 1);

    printf("\n%s\n", falhas == 0 ? "Todos os testes passaram." : "Houve falhas.");
    return falhas != 0;
}