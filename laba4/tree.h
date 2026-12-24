#ifndef TREE_H
#define TREE_H

typedef enum { NUMBER, VARIABLE, OPERATION } NodeType;

typedef struct Node {
    NodeType type;
    double value;
    char *name;
    struct Node *left, *right;
} Node;

typedef struct Trie {
    struct Trie *children[26];
    double value;
    int has_value;
} Trie;

enum { INVALID_ARGUMENT = 1, MEMORY_ERROR, VARIABLE_NOT_FOUND, MATH_ERROR };

Node *create_node(NodeType type, double value, const char *name, Node *left, Node *right);
void free_tree(Node *root);
Node *simplify_tree(Node *root);
Node *differentiate(const Node *root, const char *variable);
char *to_RPN(const char *formula);
Node *build_tree(const char *rpn);
Node *parse_expression(const char *formula);

Trie *create_trie(void);
int insert_trie(Trie *root, const char *name, double value);
int find_trie(const Trie *root, const char *name, double *value);
void free_trie(Trie *root);

double apply_operation(const char *op, double a, double b);
int calculate(const Node *root, const Trie *variables, double *result);
int value_at(const Node *root, const char *name, double x, double *result);

int bernoulli_even(int k, double *result);
int dzeta_even(int k, double epsilon, double *result);

int harmonic_numbers(int count, double *h);
int dzeta_three(double epsilon, double *result);

#endif
