/* 16 - Depth-first search, traversal order and connected components. */
#define V 6

int adj[V][V];
int seen[V];
int order[V];
int order_count;

void add_edge(int u, int v)
{
    adj[u][v] = 1;
    adj[v][u] = 1;
}

void clear_graph()
{
    int i, j;
    for (i = 0; i < V; i++) {
        for (j = 0; j < V; j++) {
            adj[i][j] = 0;
        }
    }
}

void dfs(int u)
{
    int v;
    seen[u] = 1;
    order[order_count] = u;
    order_count++;
    for (v = 0; v < V; v++) {
        if (adj[u][v] != 0 && seen[v] == 0) {
            dfs(v);
        }
    }
}

void main()
{
    int i, j, components;
    clear_graph();
    add_edge(0, 1);
    add_edge(1, 2);
    add_edge(2, 0);
    add_edge(3, 4);
    for (i = 0; i < V; i++) {
        seen[i] = 0;
    }
    order_count = 0;
    dfs(0);
    printf("DFS order from 0:");
    for (i = 0; i < order_count; i++) {
        printf(" %d", order[i]);
    }
    printf("\n");
    for (i = 0; i < V; i++) {
        seen[i] = 0;
    }
    components = 0;
    for (i = 0; i < V; i++) {
        if (seen[i] == 0) {
            components++;
            order_count = 0;
            dfs(i);
            printf("component %d:", components);
            for (j = 0; j < order_count; j++) {
                printf(" %d", order[j]);
            }
            printf("\n");
        }
    }
    printf("components: %d\n", components);
}
