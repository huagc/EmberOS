/* 12 - Singly linked list in a fixed node pool.
 * Index links keep the algorithm in LavaX's flat address space.
 */
#define POOL 32

struct Node {
    int val;
    int next;
};

struct Node nodes[POOL];
int head;
int used;

int node_new(int v)
{
    int id;
    id = used;
    used++;
    nodes[id].val = v;
    nodes[id].next = -1;
    return id;
}

void list_init()
{
    head = -1;
    used = 0;
}

void push_front(int v)
{
    int id;
    id = node_new(v);
    nodes[id].next = head;
    head = id;
}

void push_back(int v)
{
    int id, cur;
    id = node_new(v);
    if (head == -1) {
        head = id;
        return;
    }
    cur = head;
    while (nodes[cur].next != -1) {
        cur = nodes[cur].next;
    }
    nodes[cur].next = id;
}

int list_delete(int v)
{
    int cur, prev, next;
    prev = -1;
    cur = head;
    while (cur != -1) {
        next = nodes[cur].next;
        if (nodes[cur].val == v) {
            if (prev == -1) {
                head = next;
            } else {
                nodes[prev].next = next;
            }
            return 1;
        }
        prev = cur;
        cur = next;
    }
    return 0;
}

void list_reverse()
{
    int cur, prev, next;
    prev = -1;
    cur = head;
    while (cur != -1) {
        next = nodes[cur].next;
        nodes[cur].next = prev;
        prev = cur;
        cur = next;
    }
    head = prev;
}

void list_print(char *label)
{
    int cur;
    printf("%s", label);
    cur = head;
    while (cur != -1) {
        printf(" %d", nodes[cur].val);
        cur = nodes[cur].next;
    }
    printf("\n");
}

void main()
{
    list_init();
    push_back(2);
    push_back(3);
    push_back(4);
    push_front(1);
    push_front(0);
    push_back(5);
    list_print("list:   ");
    printf("delete 3 -> %d\n", list_delete(3));
    list_print("delete: ");
    list_reverse();
    list_print("reverse:");
    printf("delete 0 -> %d\n", list_delete(0));
    printf("delete 5 -> %d\n", list_delete(5));
    list_print("final:  ");
}
