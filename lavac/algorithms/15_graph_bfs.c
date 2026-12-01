/* 15 - Breadth-first search on an undirected adjacency matrix. */
#define V 6

int adj[V][V];
int dist[V];
int visited[V];
int bfs_queue[V * 2];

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

void bfs(int start)
{
    int head, tail, u, v;
    for (u = 0; u < V; u++) {
        dist[u] = -1;
        visited[u] = 0;
    }
    head = 0;
    tail = 0;
    bfs_queue[tail] = start;
    tail++;
    visited[start] = 1;
    dist[start] = 0;
    while (head < tail) {
        u = bfs_queue[head];
        head++;
        for (v = 0; v < V; v++) {
            if (adj[u][v] != 0 && visited[v] == 0) {
                visited[v] = 1;
                dist[v] = dist[u] + 1;
                bfs_queue[tail] = v;
                tail++;
            }
        }
    }
}

void main()
{
    int i;
    clear_graph();
    add_edge(0, 1);
    add_edge(0, 2);
    add_edge(1, 3);
    add_edge(2, 4);
    add_edge(3, 5);
    add_edge(4, 5);
    bfs(0);
    printf("BFS from 0:\n");
    for (i = 0; i < V; i++) {
        printf("  dist[%d] = %d\n", i, dist[i]);
    }
    bfs(3);
    printf("BFS from 3:\n");
    for (i = 0; i < V; i++) {
        printf("  dist[%d] = %d\n", i, dist[i]);
    }
}
