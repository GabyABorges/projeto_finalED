#ifndef HASH_H
#define HASH_H

#define HASH_TAM 53   /* tamanho fixo, sem rehash */
#define NOME_MAX 51   /* 50 caracteres + '\0' */

/* Cada posicao da tabela guarda uma lista encadeada (encadeamento separado) */
typedef struct NoHash {
    char nome[NOME_MAX];   /* chave: nome da cidade */
    int indice;            /* valor: indice do vertice no grafo */
    struct NoHash *prox;
} NoHash;

typedef struct {
    NoHash *tabela[HASH_TAM];
} TabelaHash;

/* djb2, resultado em unsigned int */
unsigned int djb2(const char *s);

/* posicao = djb2(nome) % 53 (usada tambem pelo comando HASH) */
int hash_posicao(const char *nome);

TabelaHash *hash_criar(void);
void hash_destruir(TabelaHash **h);

/* Retorna 1 se inseriu, 0 se o nome ja existia (cidade duplicada) */
int hash_inserir(TabelaHash *h, const char *nome, int indice);

/* Retorna o indice do vertice, ou -1 se o nome nao existe */
int hash_buscar(const TabelaHash *h, const char *nome);

#endif