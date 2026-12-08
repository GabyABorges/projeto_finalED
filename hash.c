/* hash.c - Tabela hash que traduz o NOME de uma cidade para o INDICE do vertice dela no grafo.*/
#include <stdlib.h>
#include <string.h>
#include "hash.h"

/* djb2: transforma um texto em um numero inteiro grande.
 * unsigned int: quando o numero passa do limite ele "da a volta"*/
unsigned int djb2(const char *s) {
    unsigned int h = 5381;                      /* valor inicial fixo da djb2 */
    while (*s)                                  /* ate chegar no '\0' do fim do texto */
        h = h * 33 + (unsigned char)*s++;        /* usa a letra e avanca para a proxima */
    return h;
}

/* Descobre em qual "gaveta" (posicao de 0 a 52) o nome fica. */
int hash_posicao(const char *nome) {
    return (int)(djb2(nome) % HASH_TAM);
}

/* Cria a tabela: pede memoria e deixa as 53 posicoes vazias (NULL). */
TabelaHash *hash_criar(void) {
    int i;
    TabelaHash *h = (TabelaHash *)malloc(sizeof(TabelaHash));
    if (h == NULL) return NULL;          /* nao conseguiu alocar */
    for (i = 0; i < HASH_TAM; i++)
        h->tabela[i] = NULL;            /* comeca tudo vazio */
    return h;
}

/* Libera toda a memoria da tabela. Recebe o ENDERECO do ponteiro (**h) para poder colocar o ponteiro do main.c em NULL no final.*/
void hash_destruir(TabelaHash **h) {
    int i;
    NoHash *p, *prox;
    if (h == NULL || *h == NULL) return;    /* nada para liberar */
    for (i = 0; i < HASH_TAM; i++) {        /* passa por cada uma das 53 listas */
        p = (*h)->tabela[i];
        while (p != NULL) {     /* libera cada no da lista */
            prox = p->prox;     /* guarda o proximo ANTES do free (depois nao da mais para ler) */
            free(p);
            p = prox;
        }
    }
    free(*h);               /* por ultimo, libera a propria tabela */
    *h = NULL;              /* evita usar um ponteiro que ja foi liberado */
}

/* Procura uma cidade pelo nome.
 * Calcula a posicao e percorre SO a lista dela, comparando os nomes.
 * Devolve o indice do vertice no grafo, ou -1 se a cidade nao existe. */
int hash_buscar(const TabelaHash *h, const char *nome) {
    NoHash *p = h->tabela[hash_posicao(nome)];      /* comeco da lista da posicao */
    while (p != NULL) {
        if (strcmp(p->nome, nome) == 0)          /* 0 = os nomes sao iguais */
            return p->indice;                    /* achou: devolve o indice */
        p = p->prox;                             /* anda para o proximo no */
    }
    return -1;                      /* chegou ao fim: nao existe */
}

/* Guarda o par (nome -> indice) na tabela.
 * Devolve 1 se inseriu e 0 se nao inseriu (cidade duplicada ou sem memoria).*/
int hash_inserir(TabelaHash *h, const char *nome, int indice) {
    int pos;
    NoHash *novo;
    if (hash_buscar(h, nome) != -1)     /* procura antes de inserir */
        return 0;                       /* cidade ja cadastrada */
    pos = hash_posicao(nome);            /* em qual gaveta vai ficar */
    novo = (NoHash *)malloc(sizeof(NoHash));     /* cria o novo no */
    if (novo == NULL) return 0;
    strncpy(novo->nome, nome, NOME_MAX - 1);    /* copia o nome (no maximo 50 letras) */
    novo->nome[NOME_MAX - 1] = '\0';            /* garante o '\0' no fim do texto */
    novo->indice = indice;               /* guarda o indice do vertice */
    novo->prox = h->tabela[pos];        /* insere no inicio da lista: O(1) */
    h->tabela[pos] = novo;               /* o novo no passa a ser o primeiro */
    return 1;
}