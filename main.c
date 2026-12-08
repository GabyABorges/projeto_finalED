/* RotaBR - programa principal.
   Le comandos da entrada padrao ate encontrar FIM e responde a cada um.

   Comandos:
     CIDADE nome            cadastra uma cidade
     ESTRADA a b km         cadastra estrada de mao dupla entre a e b
     VIZINHOS cidade        estradas que saem da cidade (ordem alfabetica)
     ROTA origem destino    menor caminho (Dijkstra)
     ALCANCE origem         cidades alcancaveis (BFS)
     REGIOES                regioes isoladas (DFS)
     HASH cidade            posicao da cidade na tabela hash
     FIM                    encerra

   O grafo so trabalha com indices e nao conhece a tabela hash:
   quem traduz nome -> indice e este arquivo, usando hash_buscar. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "grafo.h"
#include "hash.h"

#define LINHA_MAX 256
#define ARGS_MAX  8

/* ------------------------------------------------------------------
   Mensagens de erro e formato da saida do ROTA/HASH ficam todas aqui,
   para ser facil ajustar o formato.
   ------------------------------------------------------------------ */
#define MSG_CIDADE_DUPLICADA  "ERRO: cidade duplicada"
#define MSG_CIDADE_INEXISTENTE "ERRO: cidade %s nao encontrada"
#define MSG_LIMITE_CIDADES    "ERRO: limite de 50 cidades atingido"
#define MSG_ARGUMENTOS        "ERRO: argumentos invalidos"
#define MSG_COMANDO           "ERRO: comando invalido"
#define MSG_SEM_ROTA          "SEM ROTA"

/* Tira o '\n' e o '\r' do final da linha (arquivos do Windows). */
static void tira_fim_de_linha(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

/* Separa a linha em palavras (separadas por espaco ou tab).
   Devolve quantas palavras achou; argv[] aponta para dentro de "linha". */
static int separa_palavras(char *linha, char *argv[], int max)
{
    int argc = 0;
    char *p = strtok(linha, " \t");
    while (p != NULL && argc < max) {
        argv[argc++] = p;
        p = strtok(NULL, " \t");
    }
    return argc;
}

/* Converte texto em inteiro positivo. Devolve -1 se nao for numero valido. */
static int le_km(const char *s)
{
    char *fim;
    long v = strtol(s, &fim, 10);
    if (*s == '\0' || *fim != '\0' || v <= 0 || v > 1000000)
        return -1;
    return (int)v;
}

/* nome valido: ate 50 caracteres (cabe em NOME_MAX com o '\0') */
static int nome_valido(const char *s)
{
    return strlen(s) < NOME_MAX;
}

/* Erro em comando de cadastro (CIDADE/ESTRADA): como esses comandos nao
   imprimem nada quando dao certo, a linha "> COMANDO" so aparece aqui. */
static void erro_cadastro(const char *linha, const char *msg)
{
    printf("> %s\n%s\n", linha, msg);
}

/* ---------------- comandos ---------------- */

static void cmd_cidade(Grafo *g, TabelaHash *h, const char *linha, int argc, char *argv[])
{
    int idx;

    if (argc != 2 || !nome_valido(argv[1])) {
        erro_cadastro(linha, MSG_ARGUMENTOS);
        return;
    }
    if (hash_buscar(h, argv[1]) != -1) {         /* duplicada: quem sabe e a hash */
        erro_cadastro(linha, MSG_CIDADE_DUPLICADA);
        return;
    }
    idx = grafo_adiciona_cidade(g, argv[1]);     /* cadastra no grafo ... */
    if (idx == -1) {
        erro_cadastro(linha, MSG_LIMITE_CIDADES);
        return;
    }
    hash_inserir(h, argv[1], idx);               /* ... e guarda nome -> indice */
}

static void cmd_estrada(Grafo *g, TabelaHash *h, const char *linha, int argc, char *argv[])
{
    int a, b, km;

    if (argc != 4 || (km = le_km(argv[3])) == -1) {
        erro_cadastro(linha, MSG_ARGUMENTOS);
        return;
    }
    a = hash_buscar(h, argv[1]);
    b = hash_buscar(h, argv[2]);
    if (a == -1 || b == -1) {
        char msg[LINHA_MAX];
        snprintf(msg, sizeof(msg), MSG_CIDADE_INEXISTENTE, a == -1 ? argv[1] : argv[2]);
        erro_cadastro(linha, msg);
        return;
    }
    grafo_adiciona_estrada(g, a, b, km);
}

static void cmd_vizinhos(const Grafo *g, const TabelaHash *h, int argc, char *argv[])
{
    int a;

    if (argc != 2) {
        printf("%s\n", MSG_ARGUMENTOS);
        return;
    }
    a = hash_buscar(h, argv[1]);
    if (a == -1) {
        printf(MSG_CIDADE_INEXISTENTE "\n", argv[1]);
        return;
    }
    grafo_vizinhos(g, a);
}

static void cmd_rota(const Grafo *g, const TabelaHash *h, int argc, char *argv[])
{
    int o, d, km, tam, i;
    int caminho[MAX_CIDADES];

    if (argc != 3) {
        printf("%s\n", MSG_ARGUMENTOS);
        return;
    }
    o = hash_buscar(h, argv[1]);
    d = hash_buscar(h, argv[2]);
    if (o == -1 || d == -1) {
        printf(MSG_CIDADE_INEXISTENTE "\n", o == -1 ? argv[1] : argv[2]);
        return;
    }

    km = grafo_rota(g, o, d, caminho, &tam);
    if (km == -1) {
        printf("%s\n", MSG_SEM_ROTA);
        return;
    }

    /* formato: A -> B -> C (km) */
    for (i = 0; i < tam; i++) {
        if (i > 0)
            printf(" -> ");
        printf("%s", g->v[caminho[i]].nome);
    }
    printf(" (%d km)\n", km);
}

static void cmd_alcance(const Grafo *g, const TabelaHash *h, int argc, char *argv[])
{
    int o;

    if (argc != 2) {
        printf("%s\n", MSG_ARGUMENTOS);
        return;
    }
    o = hash_buscar(h, argv[1]);
    if (o == -1) {
        printf(MSG_CIDADE_INEXISTENTE "\n", argv[1]);
        return;
    }
    grafo_alcance(g, o);
}

static void cmd_regioes(const Grafo *g, int argc)
{
    if (argc != 1) {
        printf("%s\n", MSG_ARGUMENTOS);
        return;
    }
    grafo_regioes(g);
}

static void cmd_hash(const TabelaHash *h, int argc, char *argv[])
{
    if (argc != 2) {
        printf("%s\n", MSG_ARGUMENTOS);
        return;
    }
    if (hash_buscar(h, argv[1]) == -1) {
        printf(MSG_CIDADE_INEXISTENTE "\n", argv[1]);
        return;
    }
    printf("%s -> posicao %d\n", argv[1], hash_posicao(argv[1]));
}

/* ---------------- programa ---------------- */

int main(void)
{
    Grafo g;
    TabelaHash *h;
    char linha[LINHA_MAX];
    char copia[LINHA_MAX];
    char *argv[ARGS_MAX];
    int argc;

    grafo_inicia(&g);
    h = hash_criar();
    if (h == NULL) {
        fprintf(stderr, "sem memoria\n");
        return 1;
    }

    while (fgets(linha, sizeof(linha), stdin) != NULL) {
        tira_fim_de_linha(linha);

        strcpy(copia, linha);                    /* strtok estraga a linha */
        argc = separa_palavras(copia, argv, ARGS_MAX);
        if (argc == 0)                           /* linha em branco: ignora */
            continue;

        if (strcmp(argv[0], "FIM") == 0)
            break;

        /* CIDADE e ESTRADA nao imprimem nada (so em caso de erro) */
        if      (strcmp(argv[0], "CIDADE")   == 0) { cmd_cidade(&g, h, linha, argc, argv); continue; }
        else if (strcmp(argv[0], "ESTRADA")  == 0) { cmd_estrada(&g, h, linha, argc, argv); continue; }

        /* nos comandos de consulta, repete o comando na saida ("> COMANDO") */
        printf("> %s\n", linha);

        if      (strcmp(argv[0], "VIZINHOS") == 0) cmd_vizinhos(&g, h, argc, argv);
        else if (strcmp(argv[0], "ROTA")     == 0) cmd_rota(&g, h, argc, argv);
        else if (strcmp(argv[0], "ALCANCE")  == 0) cmd_alcance(&g, h, argc, argv);
        else if (strcmp(argv[0], "REGIOES")  == 0) cmd_regioes(&g, argc);
        else if (strcmp(argv[0], "HASH")     == 0) cmd_hash(h, argc, argv);
        else printf("%s\n", MSG_COMANDO);
    }

    grafo_destroi(&g);
    hash_destruir(&h);
    return 0;
}
