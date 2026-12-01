/* 17 - Dijkstra shortest paths on a weighted adjacency matrix. */
#define V 6
#define INF 30000

int w[V][V];
int dist[V];
int prev[V];
int done[V];

void add_edge(int u, int v, int weight)
{
    w[u][v] = weight;
    w[v][u] = weight;
}

void clear_graph()
{
    int i, j;
    for (i = 0; i < V; i++) {
        for (j = 0; j < V; j++) {
            w[i][j] = 0;
        }
    }
}

void dijkstra(int src)
{
    int i, v, u, best, iter;
    for (i = 0; i < V; i++) {
        dist[i] = INF;
        prev[i] = -1;
        done[i] = 0;
    }
    dist[src] = 0;
    for (iter = 0; iter < V; iter++) {
        u = -1;
        best = INF;
        for (i = 0; i < V; i++) {
            if (done[i] == 0 && dist[i] < best) {
                best = dist[i];
                u = i;
            }
        }
        if (u == -1) {
            break;
        }
        done[u] = 1;
        for (v = 0; v < V; v++) {
            if (w[u][v] > 0 && dist[u] + w[u][v] < dist[v]) {
                dist[v] = dist[u] + w[u][v];
                prev[v] = u;
            }
        }
    }
}

void print_path(int target)
{
    int path[V];
    int count, node, i;
    count = 0;
    node = target;
    while (node != -1) {
        path[count] = node;
        count++;
        node = prev[node];
    }
    printf("  %d:", target);
    for (i = count - 1; i >= 0; i--) {
        printf(" %d", path[i]);
    }
    printf("  dist=%d\n", dist[target]);
}

void main()
{
    int i;
    clear_graph();
    add_edge(0, 1, 7);
    add_edge(0, 2, 9);
    add_edge(0, 5, 14);
    add_edge(1, 2, 10);
    add_edge(1, 3, 15);
    add_edge(2, 3, 11);
    add_edge(2, 5, 2);
    add_edge(3, 4, 6);
    add_edge(4, 5, 9);
    dijkstra(0);
    printf("Dijkstra from 0:\n");
    for (i = 0; i < V; i++) {
        print_path(i);
    }
}
