#ifndef GRAFO_H
#define GRAFO_H

/*
 * Este arquivo só diz o que existe no grafo: as constantes, as structs e
 * as funções. O código de cada função está no grafo.c.
 *
 * As duas linhas de cima (#ifndef e #define), junto com o #endif do
 * final, impedem que o arquivo seja incluído duas vezes quando vários
 * .c usam o grafo.h.
 */

#define MAX_CIDADES 50      /* o enunciado diz que são no máximo 50 cidades */

/*
 * O NOME_MAX também pode estar definido no hash.h. Por isso usamos o
 * #ifndef: só define aqui se ainda não existir.
 * São 51 porque são 50 letras mais o '\0' do final da string.
 */
#ifndef NOME_MAX
#define NOME_MAX 51
#endif

/*
 * Cada nó desta struct é uma ESTRADA que sai de uma cidade. Vários nós
 * ligados formam a lista de adjacência dessa cidade.
 */
typedef struct Aresta {
    int destino;            /* índice da cidade onde a estrada chega */
    int km;                 /* distância da estrada em km */
    struct Aresta *prox;    /* próxima estrada da lista (NULL = acabou) */
} Aresta;

/* Um vértice é uma cidade: guarda o nome e a lista das estradas dela. */
typedef struct {
    char nome[NOME_MAX];
    Aresta *adj;            /* começo da lista de estradas (NULL = nenhuma) */
} Vertice;

/*
 * O grafo inteiro: um vetor fixo de cidades e a contagem de quantas já
 * foram cadastradas. A posição da cidade no vetor é o "índice" que a
 * tabela hash devolve.
 */
typedef struct {
    Vertice v[MAX_CIDADES];
    int n;
} Grafo;

/* Deixa o grafo vazio (n = 0). Precisa ser chamada antes de usar o grafo. */
void grafo_inicia(Grafo *g);

/*
 * Cadastra a cidade e devolve o índice dela, ou -1 se já tiver 50 cidades.
 * Verificar se o nome já existe não é com esta função: isso é trabalho da
 * tabela hash.
 */
int  grafo_adiciona_cidade(Grafo *g, const char *nome);

/*
 * Cadastra uma estrada de mão dupla entre as cidades de índice a e b.
 * Devolve 0 se deu certo e -1 se algum índice for inválido.
 */
int  grafo_adiciona_estrada(Grafo *g, int a, int b, int km);

/*
 * Comandos de consulta. Eles imprimem só o resultado: a linha "> COMANDO"
 * e as mensagens de erro são feitas no main.c.
 */
void grafo_vizinhos(const Grafo *g, int a);
void grafo_alcance(const Grafo *g, int origem);   /* usa BFS */
void grafo_regioes(const Grafo *g);               /* usa DFS */

/*
 * ROTA (Dijkstra): devolve a distância total em km do menor caminho entre
 * origem e destino e preenche caminho[] com os índices das cidades, da
 * origem até o destino, e *tam com quantas cidades tem o caminho.
 * Devolve -1 se não existe caminho.
 */
int  grafo_rota(const Grafo *g, int origem, int destino, int caminho[], int *tam);

/* Libera a memória das listas de estradas (cada malloc ganha seu free). */
void grafo_destroi(Grafo *g);

#endif
