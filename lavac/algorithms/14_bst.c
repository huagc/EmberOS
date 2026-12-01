/* 14 - Binary search tree.
 * Insert, search, inorder walk, height and delete by successor.
 */
#define BST_MAX 32

int kval[BST_MAX];
int kleft[BST_MAX];
int kright[BST_MAX];
int bst_root;
int bst_count;

int bst_new(int v)
{
    int id;
    id = bst_count;
    bst_count++;
    kval[id] = v;
    kleft[id] = -1;
    kright[id] = -1;
    return id;
}

int bst_insert(int node, int v)
{
    if (node == -1) {
        return bst_new(v);
    }
    if (v < kval[node]) {
        kleft[node] = bst_insert(kleft[node], v);
    } else if (v > kval[node]) {
        kright[node] = bst_insert(kright[node], v);
    }
    return node;
}

int bst_find(int node, int v)
{
    if (node == -1) {
        return 0;
    }
    if (v == kval[node]) {
        return 1;
    }
    if (v < kval[node]) {
        return bst_find(kleft[node], v);
    }
    return bst_find(kright[node], v);
}

int bst_min_node(int node)
{
    while (kleft[node] != -1) {
        node = kleft[node];
    }
    return node;
}

int bst_delete(int node, int v)
{
    int succ;
    if (node == -1) {
        return -1;
    }
    if (v < kval[node]) {
        kleft[node] = bst_delete(kleft[node], v);
    } else if (v > kval[node]) {
        kright[node] = bst_delete(kright[node], v);
    } else {
        if (kleft[node] == -1) {
            return kright[node];
        }
        if (kright[node] == -1) {
            return kleft[node];
        }
        succ = bst_min_node(kright[node]);
        kval[node] = kval[succ];
        kright[node] = bst_delete(kright[node], kval[succ]);
    }
    return node;
}

int bst_height(int node)
{
    int lh, rh;
    if (node == -1) {
        return 0;
    }
    lh = bst_height(kleft[node]);
    rh = bst_height(kright[node]);
    if (lh > rh) {
        return lh + 1;
    }
    return rh + 1;
}

void inorder(int node)
{
    if (node == -1) {
        return;
    }
    inorder(kleft[node]);
    printf(" %d", kval[node]);
    inorder(kright[node]);
}

void main()
{
    bst_root = -1;
    bst_count = 0;
    bst_root = bst_insert(bst_root, 50);
    bst_root = bst_insert(bst_root, 30);
    bst_root = bst_insert(bst_root, 70);
    bst_root = bst_insert(bst_root, 20);
    bst_root = bst_insert(bst_root, 40);
    bst_root = bst_insert(bst_root, 60);
    bst_root = bst_insert(bst_root, 80);
    bst_root = bst_insert(bst_root, 35);
    bst_root = bst_insert(bst_root, 45);
    bst_root = bst_insert(bst_root, 65);
    printf("inorder:");
    inorder(bst_root);
    printf("\nheight: %d\n", bst_height(bst_root));
    printf("find 40: %d\n", bst_find(bst_root, 40));
    printf("find 41: %d\n", bst_find(bst_root, 41));
    bst_root = bst_delete(bst_root, 30);
    printf("after delete 30:");
    inorder(bst_root);
    printf("\n");
    bst_root = bst_delete(bst_root, 50);
    printf("after delete 50:");
    inorder(bst_root);
    printf("\n");
}
