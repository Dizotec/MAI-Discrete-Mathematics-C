#include <float.h>
#include <math.h>
#include <stdlib.h>
#include "tree.h"

Trie *create_trie(void) {
    return calloc(1, sizeof(Trie));
}

int insert_trie(Trie *root, const char *name, double value) {
    if (!root || !name || !*name || !isfinite(value)) return INVALID_ARGUMENT;

    for (; *name; name++) {
        if (*name < 'a' || *name > 'z') return INVALID_ARGUMENT;
        int i = *name - 'a';
        if (!root->children[i]) root->children[i] = create_trie();
        root = root->children[i];
        if (!root) return MEMORY_ERROR;
    }

    root->value = value;
    root->has_value = 1;
    return 0;
}

int find_trie(const Trie *root, const char *name, double *value) {
    if (!name || !*name || !value) return INVALID_ARGUMENT;

    for (; *name; name++) {
        if (*name < 'a' || *name > 'z') return INVALID_ARGUMENT;
        if (!root) return VARIABLE_NOT_FOUND;
        root = root->children[*name - 'a'];
    }

    if (!root || !root->has_value) return VARIABLE_NOT_FOUND;
    *value = root->value;
    return 0;
}

void free_trie(Trie *root) {
    if (!root) return;
    for (int i = 0; i < 26; i++) free_trie(root->children[i]);
    free(root);
}

int calculate(const Node *root, const Trie *variables, double *result) {
    if (!root || !result) return INVALID_ARGUMENT;

    if (root->type == NUMBER) {
        *result = root->value;
        return 0;
    }
    if (root->type == VARIABLE) return find_trie(variables, root->name, result);

    double left, right = 0;
    int status = calculate(root->left, variables, &left);
    if (!status && root->right) status = calculate(root->right, variables, &right);
    if (status) return status;

    double value = apply_operation(root->name, left, right);
    if (!isfinite(value)) return MATH_ERROR;
    *result = value;
    return 0;
}

int value_at(const Node *root, const char *name, double x, double *result) {
    Trie *variables = create_trie();
    if (!variables) return MEMORY_ERROR;
    int status = insert_trie(variables, name, x);
    if (!status) status = calculate(root, variables, result);
    free_trie(variables);
    return status;
}

int dzeta_even(int k, double epsilon, double *result) {
    if (!result || epsilon <= 0 || !isfinite(epsilon)) return INVALID_ARGUMENT;

    double bernoulli;
    int status = bernoulli_even(k, &bernoulli);
    if (status) return status;

    long double pi = acosl(-1.0L);
    long double value = (k % 2 == 1 ? bernoulli : -bernoulli) / 2;
    for (int i = 1; i <= 2 * k; i++) value *= 2 * pi / i;

    if (!isfinite(value) || 4 * k * DBL_EPSILON * fabsl(value) > epsilon) return MATH_ERROR;
    *result = (double)value;
    return 0;
}

int dzeta_three(double epsilon, double *result) {
    if (!result || epsilon <= 0 || !isfinite(epsilon)) return INVALID_ARGUMENT;
    if (epsilon < 4 * DBL_EPSILON) return MATH_ERROR;

    int n = 1;
    for (double bound = 0.5; bound > epsilon / 2; bound /= 2) n++;

    double h[n + 1];
    int status = harmonic_numbers(n, h);
    if (status) return status;

    long double sum = 0, tail = 0, weight = 1;
    for (int k = 1; k <= n; k++) {
        sum += h[k] / (k * k);
        weight *= (long double)k / (n + k);
        tail += weight * (h[n] + h[k]) / (k * k);
    }

    *result = (sum + tail) / 2;
    return 0;
}
