/* 18 - Disjoint-set union (path compression + union by rank) and Kruskal. */
#define V 6
#define E 9

struct Edge {
    int u;
    int v;
    int w;
};

struct Edge edges[E];
int parent[V];
int rnk[V];

void uf_init()
{
    int i;
    for (i = 0; i < V; i++) {
        parent[i] = i;
        rnk[i] = 0;
    }
}

int uf_find(int x)
{
    if (parent[x] != x) {
        parent[x] = uf_find(parent[x]);
    }
    return parent[x];
}

int uf_union(int a, int b)
{
    int ra, rb;
    ra = uf_find(a);
    rb = uf_find(b);
    if (ra == rb) {
        return 0;
    }
    if (rnk[ra] < rnk[rb]) {
        parent[ra] = rb;
    } else if (rnk[ra] > rnk[rb]) {
        parent[rb] = ra;
    } else {
        parent[rb] = ra;
        rnk[ra]++;
    }
    return 1;
}

void sort_edges()
{
    int i, j;
    int tu, tv, tw;
    for (i = 0; i < E - 1; i++) {
        for (j = 0; j < E - 1 - i; j++) {
            if (edges[j].w > edges[j + 1].w) {
                tu = edges[j].u;
                tv = edges[j].v;
                tw = edges[j].w;
                edges[j].u = edges[j + 1].u;
                edges[j].v = edges[j + 1].v;
                edges[j].w = edges[j + 1].w;
                edges[j + 1].u = tu;
                edges[j + 1].v = tv;
                edges[j + 1].w = tw;
            }
        }
    }
}

void set_edge(int i, int u, int v, int weight)
{
    edges[i].u = u;
    edges[i].v = v;
    edges[i].w = weight;
}

void main()
{
    int i, total, chosen;
    set_edge(0, 0, 1, 4);
    set_edge(1, 0, 2, 4);
    set_edge(2, 1, 2, 2);
    set_edge(3, 1, 3, 5);
    set_edge(4, 2, 3, 5);
    set_edge(5, 2, 4, 9);
    set_edge(6, 3, 4, 9);
    set_edge(7, 3, 5, 7);
    set_edge(8, 4, 5, 7);
    sort_edges();
    uf_init();
    total = 0;
    chosen = 0;
    printf("Kruskal edges:\n");
    for (i = 0; i < E; i++) {
        if (uf_union(edges[i].u, edges[i].v)) {
            printf("  %d-%d w=%d\n", edges[i].u, edges[i].v, edges[i].w);
            total = total + edges[i].w;
            chosen++;
        }
    }
    printf("chosen=%d total=%d\n", chosen, total);
    printf("find(0)=%d find(5)=%d connected=%d\n",
           uf_find(0), uf_find(5), uf_find(0) == uf_find(5));
}
