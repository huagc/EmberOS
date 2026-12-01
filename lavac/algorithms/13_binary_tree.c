/* 13 - Binary tree traversals.
 * A small fixed tree stored in parallel arrays, with recursive pre/in/post
 * order and an array-based level order.
 */
#define TMAX 16

int value[TMAX];
int left[TMAX];
int right[TMAX];
int tree_nodes;

int tree_new(int v)
{
    int id;
    id = tree_nodes;
    tree_nodes++;
    value[id] = v;
    left[id] = -1;
    right[id] = -1;
    return id;
}

void preorder(int node)
{
    if (node == -1) {
        return;
    }
    printf(" %d", value[node]);
    preorder(left[node]);
    preorder(right[node]);
}

void inorder(int node)
{
    if (node == -1) {
        return;
    }
    inorder(left[node]);
    printf(" %d", value[node]);
    inorder(right[node]);
}

void postorder(int node)
{
    if (node == -1) {
        return;
    }
    postorder(left[node]);
    postorder(right[node]);
    printf(" %d", value[node]);
}

void levelorder(int root)
{
    int q[TMAX];
    int head, tail, node;
    head = 0;
    tail = 0;
    q[tail] = root;
    tail++;
    while (head < tail) {
        node = q[head];
        head++;
        printf(" %d", value[node]);
        if (left[node] != -1) {
            q[tail] = left[node];
            tail++;
        }
        if (right[node] != -1) {
            q[tail] = right[node];
            tail++;
        }
    }
}

void main()
{
    int root, a, b, c, d, e, f, g;
    tree_nodes = 0;
    root = tree_new(1);
    a = tree_new(2);
    b = tree_new(3);
    c = tree_new(4);
    d = tree_new(5);
    e = tree_new(6);
    f = tree_new(7);
    g = tree_new(8);
    left[root] = a;
    right[root] = b;
    left[a] = c;
    right[a] = d;
    left[b] = e;
    right[b] = f;
    left[c] = g;
    printf("preorder: ");
    preorder(root);
    printf("\n");
    printf("inorder:  ");
    inorder(root);
    printf("\n");
    printf("postorder:");
    postorder(root);
    printf("\n");
    printf("level:    ");
    levelorder(root);
    printf("\n");
}
