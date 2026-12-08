#include <stdio.h>   /* printf */
#include <stdlib.h>  /* malloc e free */
#include <string.h>  /* strcmp e strncpy */
#include <limits.h>  /* INT_MAX */
#include "grafo.h"

/*
 * Aqui fica tudo que o programa faz com o mapa: guardar as cidades e
 * as estradas, listar vizinhos, ver o alcance (BFS), contar as regiões
 * isoladas (DFS), achar o menor caminho (Dijkstra) e liberar a memória
 * no final.
 */


/*
 * Fila usada pela BFS.
 *
 * Numa fila, quem chega primeiro sai primeiro. Fizemos com um vetor e
 * dois marcadores: "inicio" mostra quem vai sair e "fim" mostra onde
 * entra o próximo. Quando os dois são iguais, a fila está vazia.
 *
 * Não precisamos de fila circular porque cada cidade entra só uma vez
 * (a BFS marca como visitada), então 50 posições são suficientes.
 */
typedef struct {
    int itens[MAX_CIDADES];   /* guarda índices de cidades */
    int inicio;
    int fim;
} Fila;

/* Deixa a fila vazia: os dois marcadores começam na posição 0. */
static void fila_inicia(Fila *f)
{
    f->inicio = 0;
    f->fim = 0;
}

/* A fila está vazia quando todo mundo que entrou já saiu. */
static int fila_vazia(Fila *f)
{
    return f->inicio == f->fim;
}

/* Coloca x no fim da fila e anda o marcador "fim" uma casa. */
static void fila_entra(Fila *f, int x)
{
    f->itens[f->fim] = x;
    f->fim++;
}

/* Tira quem está no início da fila e anda o marcador "inicio". */
static int fila_sai(Fila *f)
{
    int x = f->itens[f->inicio];
    f->inicio++;
    return x;
}


/*
 * Ordenação alfabética.
 *
 * O enunciado pede as saídas em ordem alfabética, mas as estradas ficam
 * guardadas na ordem em que foram cadastradas. Então esta função recebe
 * um vetor de índices de cidades e ordena pelo nome de cada uma.
 *
 * Usamos bubble sort: compara cada par de vizinhos e troca se estiver
 * fora de ordem. A cada volta do "for" de fora, a maior cidade "flutua"
 * até o fim, por isso o "for" de dentro vai diminuindo (qtd-1-i).
 *
 * O strcmp(a, b) devolve número positivo se "a" vem depois de "b" no
 * alfabeto, zero se são iguais e negativo se "a" vem antes.
 *
 * É O(k²), mas como k é no máximo 50, não pesa.
 */
static void ordena_cidades(const Grafo *g, int ids[], int qtd)
{
    int i, j, aux;

    for (i = 0; i < qtd - 1; i++) {
        for (j = 0; j < qtd - 1 - i; j++) {
            if (strcmp(g->v[ids[j]].nome, g->v[ids[j + 1]].nome) > 0) {
                /* está fora de ordem: troca de lugar usando "aux" */
                aux = ids[j];
                ids[j] = ids[j + 1];
                ids[j + 1] = aux;
            }
        }
    }
}


/* Começa com zero cidades. Não precisa limpar o vetor, porque só
 * usamos as primeiras "n" posições. */
void grafo_inicia(Grafo *g)
{
    g->n = 0;
}

/*
 * Cadastra uma cidade na primeira posição livre do vetor. O índice dela
 * é o valor de g->n antes de somar 1.
 *
 * Aqui não checamos se o nome já existe: isso quem faz é a tabela hash,
 * antes de chegar nesta função.
 */
int grafo_adiciona_cidade(Grafo *g, const char *nome)
{
    /* se já tem 50 cidades, não cabe mais */
    if (g->n >= MAX_CIDADES)
        return -1;

    /* copia o nome (no máximo 50 letras) e garante o '\0' no final */
    strncpy(g->v[g->n].nome, nome, NOME_MAX - 1);
    g->v[g->n].nome[NOME_MAX - 1] = '\0';

    /* cidade nova ainda não tem nenhuma estrada */
    g->v[g->n].adj = NULL;

    g->n++;                 /* agora temos uma cidade a mais */
    return g->n - 1;        /* o índice da cidade que acabou de entrar */
}

/*
 * Função auxiliar: coloca a estrada "de a para b" na lista da cidade a.
 *
 * Primeiro olhamos se essa estrada já existe. Se existir, só atualizamos
 * o km, para a mesma estrada não aparecer duas vezes. Se não existir,
 * criamos um nó novo com malloc e colocamos no começo da lista, que é
 * mais fácil do que colocar no fim. Por isso a lista fica na ordem em
 * que as estradas foram cadastradas.
 */
static int insere_aresta(Grafo *g, int a, int b, int km)
{
    Aresta *e;

    /* percorre a lista de a procurando se já tem estrada para b */
    e = g->v[a].adj;
    while (e != NULL) {
        if (e->destino == b) {
            e->km = km;     /* já existia: só troca a distância */
            return 0;
        }
        e = e->prox;
    }

    /* não existia: cria um nó novo na memória */
    e = malloc(sizeof(Aresta));
    if (e == NULL)          /* malloc falhou (sem memória) */
        return -1;

    e->destino = b;
    e->km = km;

    /* A ordem importa: primeiro o "prox" do nó novo aponta para o antigo
     * primeiro da lista, e só depois a lista passa a começar no nó novo.
     * Se fosse o contrário, perderíamos o resto da lista. */
    e->prox = g->v[a].adj;
    g->v[a].adj = e;
    return 0;
}

/* A estrada é de mão dupla (vale de a para b e de b para a), então
 * inserimos duas vezes, uma na lista de cada cidade. */
int grafo_adiciona_estrada(Grafo *g, int a, int b, int km)
{
    /* confere se os índices existem (entre 0 e n-1) */
    if (a < 0 || a >= g->n || b < 0 || b >= g->n)
        return -1;

    /* estrada de uma cidade para ela mesma não faz sentido: ignora */
    if (a == b)
        return 0;

    if (insere_aresta(g, a, b, km) != 0)
        return -1;
    if (insere_aresta(g, b, a, km) != 0)
        return -1;
    return 0;
}


/*
 * VIZINHOS: mostra as cidades ligadas direto à cidade a, com o km, em
 * ordem alfabética.
 *
 * Como a lista está na ordem de cadastro, primeiro copiamos os ponteiros
 * das estradas para um vetor, depois ordenamos esse vetor pelo nome da
 * cidade de destino e por fim imprimimos.
 */
void grafo_vizinhos(const Grafo *g, int a)
{
    const Aresta *lista[MAX_CIDADES];   /* vetor com as estradas de a */
    const Aresta *aux;
    const Aresta *e;
    int qtd = 0;
    int i, j;

    /* copia cada estrada da lista encadeada para o vetor */
    for (e = g->v[a].adj; e != NULL; e = e->prox) {
        lista[qtd] = e;
        qtd++;
    }

    /* bubble sort igual ao da ordena_cidades, só que comparando o nome
     * da cidade de DESTINO de cada estrada */
    for (i = 0; i < qtd - 1; i++) {
        for (j = 0; j < qtd - 1 - i; j++) {
            if (strcmp(g->v[lista[j]->destino].nome,
                       g->v[lista[j + 1]->destino].nome) > 0) {
                aux = lista[j];
                lista[j] = lista[j + 1];
                lista[j + 1] = aux;
            }
        }
    }

    /* imprime "nome km", um por linha */
    for (i = 0; i < qtd; i++)
        printf("%s %d\n", g->v[lista[i]->destino].nome, lista[i]->km);
}


/*
 * ALCANCE (BFS, busca em largura): mostra todas as cidades que dá para
 * alcançar saindo da origem.
 *
 * A ideia é visitar a origem, depois os vizinhos dela, depois os vizinhos
 * dos vizinhos, e assim por diante, camada por camada. Quem garante essa
 * ordem é a fila: quem entra primeiro é visitado primeiro.
 *
 * O vetor "visitado" marca as cidades que já entraram na fila. Sem ele,
 * as estradas de ida e volta fariam o programa entrar em loop.
 *
 * Tudo que entra na fila (menos a origem) é uma cidade alcançável, então
 * guardamos em achadas[] e no final ordenamos e imprimimos.
 *
 * O custo da busca é O(V + E): cada cidade e cada estrada são olhadas
 * uma vez.
 */
void grafo_alcance(const Grafo *g, int origem)
{
    int visitado[MAX_CIDADES] = {0};   /* 0 = não visitada, 1 = visitada */
    int achadas[MAX_CIDADES];          /* cidades alcançadas (sem a origem) */
    int qtd = 0;                       /* quantas cidades achamos */
    int u, i;
    const Aresta *e;
    Fila f;

    /* começa pela origem: marca como visitada e coloca na fila */
    fila_inicia(&f);
    visitado[origem] = 1;
    fila_entra(&f, origem);

    /* enquanto ainda tem cidade na fila para visitar */
    while (!fila_vazia(&f)) {
        u = fila_sai(&f);              /* pega a próxima cidade da fila */

        /* olha todas as estradas que saem de u */
        for (e = g->v[u].adj; e != NULL; e = e->prox) {
            /* se a cidade do outro lado ainda não foi visitada... */
            if (!visitado[e->destino]) {
                /* marcamos na hora que ela ENTRA na fila (e não quando
                 * sai), para a mesma cidade nunca entrar duas vezes */
                visitado[e->destino] = 1;
                fila_entra(&f, e->destino);     /* visita depois */
                achadas[qtd] = e->destino;      /* guarda para imprimir */
                qtd++;
            }
        }
    }

    /* o enunciado pede em ordem alfabética */
    ordena_cidades(g, achadas, qtd);

    /* imprime separando por espaço (sem espaço sobrando no final) */
    for (i = 0; i < qtd; i++) {
        if (i > 0)
            printf(" ");
        printf("%s", g->v[achadas[i]].nome);
    }
    printf("\n");
}


/*
 * REGIOES (DFS, busca em profundidade): conta quantas regiões isoladas
 * existem e quais cidades ficam em cada uma.
 *
 * Uma região é um grupo de cidades ligadas entre si por estradas, direta
 * ou indiretamente. Cidades de regiões diferentes não têm caminho entre
 * elas.
 *
 * A DFS vai "fundo": visita uma cidade, chama a si mesma (recursão) para
 * um vizinho que ainda não foi visitado e só volta quando não tem mais
 * para onde ir. Tudo que ela visita a partir de uma cidade é a região
 * inteira dessa cidade.
 *
 * O custo é O(V + E), e a recursão tem no máximo 50 níveis.
 */

/*
 * DFS recursiva a partir da cidade u.
 *   visitado[]: quem já foi visitado
 *   membros[]:  as cidades da região atual
 *   qtd:        quantas cidades já estão em membros[]. Vai por ponteiro
 *               para a contagem valer também fora da função.
 */
static void dfs(const Grafo *g, int u, int visitado[], int membros[], int *qtd)
{
    const Aresta *e;

    visitado[u] = 1;        /* marca u como visitada */
    membros[*qtd] = u;      /* coloca u na lista da região */
    (*qtd)++;

    /* para cada estrada de u, se a cidade do outro lado ainda não foi
     * visitada, "mergulha" nela (chamada recursiva) */
    for (e = g->v[u].adj; e != NULL; e = e->prox) {
        if (!visitado[e->destino])
            dfs(g, e->destino, visitado, membros, qtd);
    }
}

/*
 * Como o grafo_regioes funciona: percorremos as cidades em ordem
 * alfabética e, a cada cidade que ainda não foi visitada, sabemos que é
 * uma região nova e disparamos a DFS. Como começamos sempre pela menor
 * cidade, as regiões já saem ordenadas pela primeira cidade, como o
 * enunciado pede. No final, ordenamos as cidades dentro de cada região.
 *
 * Para guardar tudo usamos dois vetores: todos[] tem as cidades de todas
 * as regiões, uma região depois da outra, e inicio[r] diz em que posição
 * de todos[] a região r começa.
 */
void grafo_regioes(const Grafo *g)
{
    int ordem[MAX_CIDADES];        /* todas as cidades em ordem alfabética */
    int todos[MAX_CIDADES];        /* cidades de todas as regiões, uma região
                                      depois da outra */
    int inicio[MAX_CIDADES + 1];   /* inicio[r] = posição em todos[] onde a
                                      região r começa */
    int visitado[MAX_CIDADES] = {0};
    int qtd = 0;                   /* quantas cidades já foram guardadas */
    int regioes = 0;               /* quantas regiões já achamos */
    int i, r, j;

    /* monta o vetor 0,1,2,... e ordena pelo nome das cidades */
    for (i = 0; i < g->n; i++)
        ordem[i] = i;
    ordena_cidades(g, ordem, g->n);

    /* cidade ainda não visitada = região nova */
    for (i = 0; i < g->n; i++) {
        if (!visitado[ordem[i]]) {
            inicio[regioes] = qtd;      /* essa região começa aqui */
            regioes++;
            dfs(g, ordem[i], visitado, todos, &qtd);
        }
    }
    inicio[regioes] = qtd;   /* marca onde termina a última região */

    printf("%d regioes\n", regioes);

    /* imprime cada região */
    for (r = 0; r < regioes; r++) {
        /* a DFS guarda na ordem em que visitou, então ordenamos só as
         * cidades dessa região (do início dela até o início da próxima) */
        ordena_cidades(g, &todos[inicio[r]], inicio[r + 1] - inicio[r]);

        printf("Regiao %d:", r + 1);
        for (j = inicio[r]; j < inicio[r + 1]; j++)
            printf(" %s", g->v[todos[j]].nome);
        printf("\n");
    }
}


/*
 * ROTA (Dijkstra, versão O(V²) sem heap): acha o menor caminho em km
 * entre duas cidades.
 *
 * Por que Dijkstra e não BFS: a BFS acha o caminho com menos estradas,
 * mas o que queremos é o caminho com menos km, e os dois nem sempre
 * são o mesmo.
 *
 * A ideia é sempre "fechar" a cidade aberta que está mais perto da
 * origem, porque a distância dela já não pode melhorar. Depois olhamos
 * as estradas dela para ver se algum vizinho fica mais perto passando
 * por ela (isso é o relaxamento).
 *
 * Usamos três vetores, com uma posição por cidade:
 *   dist[v]:     menor distância conhecida da origem até v
 *                (INT_MAX quer dizer infinito, ainda não alcançada)
 *   anterior[v]: de qual cidade viemos para chegar em v pelo menor caminho
 *   fechada[v]:  1 quando a distância de v já é definitiva
 *
 * Devolve a distância total em km e preenche caminho[] com os índices
 * das cidades, da origem até o destino. Devolve -1 se não existe caminho.
 *
 * O custo é O(V²): até V voltas, cada uma com uma varredura de V cidades
 * para achar a mais próxima, mais O(E) para relaxar as estradas.
 */
int grafo_rota(const Grafo *g, int origem, int destino, int caminho[], int *tam)
{
    int dist[MAX_CIDADES], anterior[MAX_CIDADES], fechada[MAX_CIDADES];
    int i, u, k, n, aux;
    const Aresta *e;

    /* no começo ninguém foi alcançado, só a origem (distância 0) */
    for (i = 0; i < g->n; i++) {
        dist[i] = INT_MAX;
        anterior[i] = -1;
        fechada[i] = 0;
    }
    dist[origem] = 0;

    for (k = 0; k < g->n; k++) {
        /* escolhe a cidade aberta com menor distância (varredura O(V)).
         * Cidades com distância infinita são ignoradas: assim nunca
         * somamos em cima de INT_MAX, o que estouraria o número. */
        u = -1;
        for (i = 0; i < g->n; i++)
            if (!fechada[i] && dist[i] != INT_MAX && (u == -1 || dist[i] < dist[u]))
                u = i;
        if (u == -1)                 /* só restam cidades inalcançáveis */
            break;
        fechada[u] = 1;
        if (u == destino)            /* já achamos o destino, pode parar */
            break;

        /* relaxa as estradas que saem de u: se chegar ao vizinho passando
         * por u é mais curto do que ele já tinha, atualiza a distância e
         * lembra que viemos de u */
        for (e = g->v[u].adj; e != NULL; e = e->prox) {
            if (!fechada[e->destino] && dist[u] + e->km < dist[e->destino]) {
                dist[e->destino] = dist[u] + e->km;
                anterior[e->destino] = u;
            }
        }
    }

    if (dist[destino] == INT_MAX)
        return -1;                   /* sem rota */

    /* remonta o caminho de trás para frente, seguindo o anterior[] do
     * destino até a origem (que tem anterior -1), e depois inverte o
     * vetor para ficar na ordem certa */
    n = 0;
    for (u = destino; u != -1; u = anterior[u])
        caminho[n++] = u;
    for (i = 0; i < n / 2; i++) {
        aux = caminho[i];
        caminho[i] = caminho[n - 1 - i];
        caminho[n - 1 - i] = aux;
    }
    *tam = n;
    return dist[destino];
}


/*
 * Devolve a memória: cada estrada foi criada com malloc, então precisa
 * de um free.
 *
 * Guardamos o "prox" antes de dar free, porque depois de liberar o nó
 * não dá mais para ler o que tinha dentro dele.
 */
void grafo_destroi(Grafo *g)
{
    int i;
    Aresta *e, *prox;

    for (i = 0; i < g->n; i++) {
        e = g->v[i].adj;
        while (e != NULL) {
            prox = e->prox;     /* guarda o próximo antes de liberar */
            free(e);
            e = prox;
        }
        g->v[i].adj = NULL;
    }
    g->n = 0;
}
