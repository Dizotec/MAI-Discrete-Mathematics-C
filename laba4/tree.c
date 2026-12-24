#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "tree.h"

Node *create_node(NodeType type, double value, const char *name, Node *left, Node *right) {
    Node *node = malloc(sizeof(Node));
    if (node == NULL) {
        return NULL;
    }

    node->type = type;
    node->value = value;
    node->left = left;
    node->right = right;
    node->name = NULL;

    if (name != NULL) {
        node->name = malloc(strlen(name) + 1);
        if (node->name == NULL) {
            free(node);
            return NULL;
        }
        strcpy(node->name, name);
    }

    return node;
}

void free_tree(Node *root) {
    if (root == NULL) {
        return;
    }

    free_tree(root->left);
    free_tree(root->right);
    free(root->name);
    free(root);
}

static int same_tree(const Node *a, const Node *b) {
    if (a == b) return 1;
    if (a == NULL || b == NULL || a->type != b->type) return 0;
    if (a->type == NUMBER) return a->value == b->value;
    if (strcmp(a->name, b->name) != 0) return 0;
    return same_tree(a->left, b->left) && same_tree(a->right, b->right);
}

static Node *set_number(Node *root, double value) {
    free_tree(root->left);
    free_tree(root->right);
    free(root->name);
    root->type = NUMBER;
    root->value = value;
    root->name = NULL;
    root->left = NULL;
    root->right = NULL;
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
    if (strcmp(op, "log") == 0) {
        if (a <= 0 || b <= 0 || b == 1) return NAN;
        return log(a) / log(b);
    }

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
    if (node->type == OPERATION && *node->name == '*') {
        if (node->left->type == NUMBER) {
            *factor = node->left->value;
            return node->right;
        }
        if (node->right->type == NUMBER) {
            *factor = node->right->value;
            return node->left;
        }
    }
    return node;
}

Node *simplify_tree(Node *root) {
    if (root == NULL || root->type != OPERATION) return root;

    root->left = simplify_tree(root->left);
    if (root->left == NULL) goto error;
    if (root->right != NULL) {
        root->right = simplify_tree(root->right);
        if (root->right == NULL) goto error;
    }

    Node *left = root->left;
    Node *right = root->right;
    char op = *root->name;

    if (op == '`') {
        if (right == NULL || right->type != VARIABLE) goto error;
        Node *result = differentiate(left, right->name);
        free_tree(root);
        return result;
    }


    if (left->type == NUMBER && (right == NULL || right->type == NUMBER)) {
        double value = apply_operation(root->name, left->value, right ? right->value : 0);
        if (!isfinite(value)) goto error;
        return set_number(root, value);
    }
    if (right == NULL) return root;

    int left_zero = left->type == NUMBER && left->value == 0;
    int right_zero = right->type == NUMBER && right->value == 0;
    int left_one = left->type == NUMBER && left->value == 1;
    int right_one = right->type == NUMBER && right->value == 1;

    if (op == '+' || op == '-') {
        if (right_zero) return keep_child(root, left);
        if (op == '+' && left_zero) return keep_child(root, right);
        double a, b;
        Node *first = get_term(left, &a);
        Node *second = get_term(right, &b);
        if (same_tree(first, second)) {
            double factor = op == '+' ? a + b : a - b;
            if (!isfinite(factor)) return root;
            if (factor == 0) return set_number(root, 0);
            if (second != right) root->right = keep_child(right, second);
            if (factor == 1) return keep_child(root, second);
            root->name[0] = '*';
            set_number(left, factor);
        }
    }
    else if (op == '*') {
        if (left_zero || right_zero) return set_number(root, 0);
        if (left_one) return keep_child(root, right);
        if (right_one) return keep_child(root, left);
    }
    else if (op == '/') {
        if (right_zero) goto error;
        if (left_zero) return set_number(root, 0);
        if (right_one) return keep_child(root, left);
        if (same_tree(left, right)) return set_number(root, 1);
    }
    else if (op == '^') {
        if (right_zero || left_one) return set_number(root, 1);
        if (right_one) return keep_child(root, left);
    }
    return root;

error:
    free_tree(root);
    return NULL;
}

static Node *number(double value) {
    return create_node(NUMBER, value, NULL, NULL, NULL);
}

static Node *unary(const char *op, Node *left) {
    if (left == NULL) return NULL;
    Node *node = create_node(OPERATION, 0, op, left, NULL);
    if (node == NULL) free_tree(left);
    return node;
}

static Node *binary(const char *op, Node *left, Node *right) {
    Node *node = NULL;
    if (left != NULL && right != NULL) {
        node = create_node(OPERATION, 0, op, left, right);
    }
    if (node == NULL) {
        free_tree(left);
        free_tree(right);
    }
    return node;
}

static Node *copy_tree(const Node *root) {
    if (root == NULL) return NULL;
    if (root->type != OPERATION) {
        return create_node(root->type, root->value, root->name, NULL, NULL);
    }
    if (root->right == NULL) return unary(root->name, copy_tree(root->left));
    return binary(root->name, copy_tree(root->left), copy_tree(root->right));
}

static int depends_on(const Node *root, const char *variable) {
    if (root == NULL || root->type == NUMBER) return 0;
    if (root->type == VARIABLE) return strcmp(root->name, variable) == 0;
    return depends_on(root->left, variable) || depends_on(root->right, variable);
}

static Node *derivative(const Node *root, const char *variable) {
    if (root == NULL) return NULL;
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
    if (du == NULL) return NULL;

    if (*op == '~') return unary("~", du);
    if (*op == '#') return binary("/", unary("~", du), binary("^", copy_tree(u), number(2)));
    if (strcmp(op, "ln") == 0) return binary("/", du, copy_tree(u));
    if (strcmp(op, "sin") == 0) return binary("*", unary("cos", copy_tree(u)), du);
    if (strcmp(op, "cos") == 0) return binary("*", unary("~", unary("sin", copy_tree(u))), du);
    if (strcmp(op, "tg") == 0) {
        return binary("/", du, binary("^", unary("cos", copy_tree(u)), number(2)));
    }
    if (strcmp(op, "ctg") == 0) {
        return binary("/", unary("~", du), binary("^", unary("sin", copy_tree(u)), number(2)));
    }

    if (*op == '^' && !depends_on(v, variable)) {
        Node *power = binary("^", copy_tree(u), binary("-", copy_tree(v), number(1)));
        return binary("*", binary("*", copy_tree(v), power), du);
    }

    Node *dv = derivative(v, variable);
    if (*op == '+' || *op == '-') return binary(op, du, dv);
    if (*op == '*') {
        return binary("+", binary("*", du, copy_tree(v)), binary("*", copy_tree(u), dv));
    }
    if (*op == '/') {
        Node *a = binary("*", du, copy_tree(v));
        Node *b = binary("*", copy_tree(u), dv);
        return binary("/", binary("-", a, b), binary("^", copy_tree(v), number(2)));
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
    if (variable == NULL || *variable == '\0') return NULL;
    if (strspn(variable, "abcdefghijklmnopqrstuvwxyz") != strlen(variable)) return NULL;
    return simplify_tree(derivative(root, variable));
}
