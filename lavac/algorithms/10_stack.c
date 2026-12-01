/* 10 - Array stack and bracket matching. */
#define STACK_MAX 64

char stack[STACK_MAX];
int top;

void stack_init()
{
    top = 0;
}

int stack_push(char c)
{
    if (top >= STACK_MAX) {
        return 0;
    }
    stack[top] = c;
    top++;
    return 1;
}

int stack_pop(char *out)
{
    if (top <= 0) {
        return 0;
    }
    top--;
    *out = stack[top];
    return 1;
}

char stack_peek()
{
    if (top <= 0) {
        return 0;
    }
    return stack[top - 1];
}

int brackets_ok(char *s)
{
    int i;
    char c, want;
    stack_init();
    for (i = 0; s[i] != 0; i++) {
        c = s[i];
        if (c == '(' || c == '[' || c == '{') {
            if (!stack_push(c)) {
                return 0;
            }
        } else if (c == ')' || c == ']' || c == '}') {
            if (!stack_pop(&want)) {
                return 0;
            }
            if (c == ')' && want != '(') {
                return 0;
            }
            if (c == ']' && want != '[') {
                return 0;
            }
            if (c == '}' && want != '{') {
                return 0;
            }
        }
    }
    return top == 0;
}

void check(char *s)
{
    printf("%s -> %d\n", s, brackets_ok(s));
}

void main()
{
    check("()[]{}");
    check("((()))");
    check("([{}])");
    check("([)]");
    check("(]");
    check("(((");
    check(")))");
    check("a(b[c]{d})e");
}
