#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "tree.h"

Node *create_node(NodeType type, double value, const char *name, Node *left, Node *right) {
    Node *node = malloc(sizeof(Node));
    if (!node) return NULL;
    *node = (Node){type, value, NULL, left, right};
    if (name) {
        node->name = malloc(strlen(name) + 1);
        if (!node->name) {
            free(node);
            return NULL;
        }
        strcpy(node->name, name);
    }
    return node;
}

void free_tree(Node *root) {
    if (!root) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root->name);
    free(root);
}

static int same_tree(const Node *a, const Node *b) {
    if (a == b) return 1;
    if (!a || !b || a->type != b->type) return 0;
    if (a->type == NUMBER) return a->value == b->value;
    if (strcmp(a->name, b->name) != 0) return 0;
    return same_tree(a->left, b->left) && same_tree(a->right, b->right);
}

static Node *set_number(Node *root, double value) {
    free_tree(root->left);
    free_tree(root->right);
    free(root->name);
    *root = (Node){.type = NUMBER, .value = value};
    return root;
}

static Node *keep_child(Node *root, Node *child) {
    if (root->left == child) root->left = NULL;
    else root->right = NULL;
    free_tree(root);
    return child;
}

double apply_operation(const char *op, double a, double b) {
    switch (*op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/': return b == 0 ? NAN : a / b;
        case '^': return pow(a, b);
        case '~': return -a;
        case '#': return a == 0 ? NAN : 1 / a;
    }

    if (strcmp(op, "ln") == 0) return a > 0 ? log(a) : NAN;
    if (strcmp(op, "log") == 0) return a > 0 && b > 0 && b != 1 ? log(a) / log(b) : NAN;

    double pi = acos(-1.0);
    double angle = fabs(remainder(a, pi));
    double s = angle == 0 ? 0 : sin(a);
    double c = angle == pi / 2 ? 0 : cos(a);
    if (strcmp(op, "sin") == 0) return s;
    if (strcmp(op, "cos") == 0) return c;
    if (strcmp(op, "tg") == 0) return c == 0 ? NAN : s / c;
    if (strcmp(op, "ctg") == 0) return s == 0 ? NAN : c / s;
    return NAN;
}

static Node *get_term(Node *node, double *factor) {
    *factor = 1;
    if (node->type != OPERATION || *node->name != '*') return node;
    if (node->left->type == NUMBER) {
        *factor = node->left->value;
        return node->right;
    }
    if (node->right->type == NUMBER) {
        *factor = node->right->value;
        return node->left;
    }
    return node;
}

static int is_number(const Node *node, double value) {
    return node->type == NUMBER && node->value == value;
}

Node *simplify_tree(Node *root) {
    if (!root || root->type != OPERATION) return root;

    root->left = simplify_tree(root->left);
    if (!root->left) {
        free_tree(root);
        return NULL;
    }
    if (root->right) {
        root->right = simplify_tree(root->right);
        if (!root->right) {
            free_tree(root);
            return NULL;
        }
    }

    Node *left = root->left, *right = root->right;
    char op = *root->name;

    if (op == '`') {
        if (!right || right->type != VARIABLE) {
            free_tree(root);
            return NULL;
        }
        Node *result = differentiate(left, right->name);
        free_tree(root);
        return result;
    }

    if (left->type == NUMBER && (!right || right->type == NUMBER)) {
        double value = apply_operation(root->name, left->value, right ? right->value : 0);
        if (!isfinite(value)) {
            free_tree(root);
            return NULL;
        }
        return set_number(root, value);
    }
    if (!right) return root;

    if (op == '+' || op == '-') {
        if (is_number(right, 0)) return keep_child(root, left);
        if (op == '+' && is_number(left, 0)) return keep_child(root, right);

        double a, b;
        Node *first = get_term(left, &a);
        Node *second = get_term(right, &b);
        if (!same_tree(first, second)) return root;
        double factor = op == '+' ? a + b : a - b;
        if (!isfinite(factor)) return root;
        if (factor == 0) return set_number(root, 0);
        if (second != right) root->right = keep_child(right, second);
        if (factor == 1) return keep_child(root, second);
        root->name[0] = '*';
        set_number(left, factor);
    }
    else if (op == '*' || op == '/') {
        if (op == '/' && is_number(right, 0)) {
            free_tree(root);
            return NULL;
        }
        if (is_number(left, 0) || is_number(right, 0)) return set_number(root, 0);
        if (is_number(right, 1)) return keep_child(root, left);
        if (op == '*' && is_number(left, 1)) return keep_child(root, right);
        if (op == '/' && same_tree(left, right)) return set_number(root, 1);
    }
    else if (op == '^') {
        if (is_number(right, 0) || is_number(left, 1)) return set_number(root, 1);
        if (is_number(right, 1)) return keep_child(root, left);
    }
    return root;

}

static Node *number(double value) {
    return create_node(NUMBER, value, NULL, NULL, NULL);
}

static Node *unary(const char *op, Node *left) {
    if (!left) return NULL;
    Node *node = create_node(OPERATION, 0, op, left, NULL);
    if (!node) free_tree(left);
    return node;
}

static Node *binary(const char *op, Node *left, Node *right) {
    Node *node = NULL;
    if (left && right) node = create_node(OPERATION, 0, op, left, right);
    if (!node) {
        free_tree(left);
        free_tree(right);
    }
    return node;
}

static Node *square(Node *base) {
    return binary("^", base, number(2));
}

static Node *copy_tree(const Node *root) {
    if (!root) return NULL;
    if (root->type != OPERATION) return create_node(root->type, root->value, root->name, NULL, NULL);
    if (!root->right) return unary(root->name, copy_tree(root->left));
    return binary(root->name, copy_tree(root->left), copy_tree(root->right));
}

static int depends_on(const Node *root, const char *variable) {
    if (!root || root->type == NUMBER) return 0;
    if (root->type == VARIABLE) return strcmp(root->name, variable) == 0;
    return depends_on(root->left, variable) || depends_on(root->right, variable);
}

static Node *derivative(const Node *root, const char *variable) {
    if (!root) return NULL;
    if (root->type == NUMBER) return number(0);
    if (root->type == VARIABLE) return number(strcmp(root->name, variable) == 0);

    const char *op = root->name;
    const Node *u = root->left;
    const Node *v = root->right;

    if (strcmp(op, "log") == 0) {
        Node *ratio = binary("/", unary("ln", copy_tree(u)), unary("ln", copy_tree(v)));
        Node *result = derivative(ratio, variable);
        free_tree(ratio);
        return result;
    }

    Node *du = derivative(u, variable);
    if (!du) return NULL;

    if (*op == '~') return unary("~", du);
    if (*op == '#') return binary("/", unary("~", du), square(copy_tree(u)));
    if (strcmp(op, "ln") == 0) return binary("/", du, copy_tree(u));
    if (strcmp(op, "sin") == 0) return binary("*", unary("cos", copy_tree(u)), du);
    if (strcmp(op, "cos") == 0) return binary("*", unary("~", unary("sin", copy_tree(u))), du);
    if (strcmp(op, "tg") == 0) return binary("/", du, square(unary("cos", copy_tree(u))));
    if (strcmp(op, "ctg") == 0) return binary("/", unary("~", du), square(unary("sin", copy_tree(u))));

    if (*op == '^' && !depends_on(v, variable)) {
        Node *power = binary("^", copy_tree(u), binary("-", copy_tree(v), number(1)));
        return binary("*", binary("*", copy_tree(v), power), du);
    }

    Node *dv = derivative(v, variable);
    if (*op == '+' || *op == '-') return binary(op, du, dv);
    if (*op == '*' || *op == '/') {
        Node *a = binary("*", du, copy_tree(v));
        Node *b = binary("*", copy_tree(u), dv);
        if (*op == '*') return binary("+", a, b);
        return binary("/", binary("-", a, b), square(copy_tree(v)));
    }
    if (*op == '^') {
        Node *a = binary("*", dv, unary("ln", copy_tree(u)));
        Node *b = binary("*", copy_tree(v), binary("/", du, copy_tree(u)));
        return binary("*", copy_tree(root), binary("+", a, b));
    }

    free_tree(du);
    free_tree(dv);
    return NULL;
}

Node *differentiate(const Node *root, const char *variable) {
    if (!variable || !*variable) return NULL;
    if (strspn(variable, "abcdefghijklmnopqrstuvwxyz") != strlen(variable)) return NULL;
    return simplify_tree(derivative(root, variable));
}

static void collect_terms(const Node *root, double *coef, double factor) {
    if (root->type == NUMBER) coef[0] += factor * root->value;
    else if (root->type == VARIABLE) coef[1] += factor;
    else if (*root->name == '+') {
        collect_terms(root->left, coef, factor);
        collect_terms(root->right, coef, factor);
    }
    else if (*root->name == '*') {
        collect_terms(root->right, coef, factor * root->left->value);
    }
    else if (*root->name == '^') coef[(int)root->right->value] += factor;
}

static int next_derivative(Node **p, int order, double slope) {
    int degree = order + 1;
    Node *d = differentiate(*p, "t");
    if (!d) return MEMORY_ERROR;

    double coef[degree + 1];
    for (int i = 0; i <= degree; i++) coef[i] = 0;
    collect_terms(d, coef, slope);
    collect_terms(d, coef + 2, 1);
    free_tree(d);

    Node *sum = number(coef[0] / order);
    for (int i = 1; i <= degree && sum; i++) {
        if (coef[i] == 0) continue;
        Node *t = create_node(VARIABLE, 0, "t", NULL, NULL);
        Node *power = binary("^", t, number(i));
        Node *term = binary("*", number(coef[i] / order), power);
        sum = binary("+", sum, term);
    }
    if (!sum) return MEMORY_ERROR;
    free_tree(*p);
    *p = simplify_tree(sum);
    return *p == NULL ? MATH_ERROR : 0;
}

static int derivative_at_zero(const Node *root, double *result) {
    Node *d = differentiate(root, "x");
    if (!d) return MEMORY_ERROR;
    int status = value_at(d, "x", 0, result);
    free_tree(d);
    return status;
}

int bernoulli_even(int k, double *result) {
    if (k < 1 || !result) return INVALID_ARGUMENT;
    if (k >= DBL_MAX_EXP / 2) return MATH_ERROR;
    int n = 2 * k;

    Node *t = parse_expression("1/(c_e^x+1)-0.5");
    if (!t) return MEMORY_ERROR;
    double t0, slope, value;
    int status = value_at(t, "x", 0, &t0);
    if (!status) status = derivative_at_zero(t, &slope);
    free_tree(t);
    if (status) return status;

    Node *p = create_node(VARIABLE, 0, "t", NULL, NULL);
    if (!p) return MEMORY_ERROR;
    for (int i = 1; i < n && !status; i++) status = next_derivative(&p, i, slope);
    if (!status) status = value_at(p, "t", t0, &value);
    free_tree(p);
    if (status) return status;

    value /= 1 - pow(2, n);
    for (int i = 2; i <= n; i++) value *= i;
    if (!isfinite(value) || value == 0) return MATH_ERROR;
    *result = value;
    return 0;
}

int harmonic_numbers(int count, double *h) {
    if (count < 1 || !h) return INVALID_ARGUMENT;
    Node *base = parse_expression("-ln(1-x)/(1-x)"); // производящая 
    if (!base) return MEMORY_ERROR;

    Node *g = NULL;
    double factorial = 1, value;
    int status = 0;
    h[0] = 0;
    for (int n = 1; n <= count; n++) {
        status = derivative_at_zero(n == 1 ? base : g, &value);
        free_tree(g);
        if (status) break;
        factorial *= n;
        h[n] = value / factorial;
        if (n == count) break;

        Node *term = binary("*", number(factorial), copy_tree(base->left));
        Node *top = binary("+", number(value), term);
        Node *bottom = binary("^", copy_tree(base->right), number(n + 1));
        g = binary("/", top, bottom);
        if (!g) {
            status = MEMORY_ERROR;
            break;
        }
    }
    free_tree(base);
    return status;
}
