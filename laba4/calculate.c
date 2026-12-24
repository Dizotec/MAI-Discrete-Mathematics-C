#include <math.h>
#include <stdlib.h>
#include "tree.h"

Trie *create_trie(void) {
    return calloc(1, sizeof(Trie));
}

int insert_trie(Trie *root, const char *name, double value) {
    if (root == NULL || name == NULL || *name == '\0' || !isfinite(value)) {
        return INVALID_ARGUMENT;
    }

    for (const char *c = name; *c != '\0'; c++) {
        if (*c < 'a' || *c > 'z') return INVALID_ARGUMENT;
        int index = *c - 'a';
        if (root->children[index] == NULL) {
            root->children[index] = create_trie();
            if (root->children[index] == NULL) return MEMORY_ERROR;
        }
        root = root->children[index];
    }

    root->value = value;
    root->has_value = 1;
    return 0;
}

int find_trie(const Trie *root, const char *name, double *value) {
    if (name == NULL || *name == '\0' || value == NULL) return INVALID_ARGUMENT;

    for (const char *c = name; *c != '\0'; c++) {
        if (*c < 'a' || *c > 'z') return INVALID_ARGUMENT;
        if (root == NULL) return VARIABLE_NOT_FOUND;
        root = root->children[*c - 'a'];
    }

    if (root == NULL || !root->has_value) return VARIABLE_NOT_FOUND;
    *value = root->value;
    return 0;
}

void free_trie(Trie *root) {
    if (root == NULL) return;

    for (int i = 0; i < 26; i++) {
        free_trie(root->children[i]);
    }
    free(root);
}

int calculate(const Node *root, const Trie *variables, double *result) {
    if (root == NULL || result == NULL) return INVALID_ARGUMENT;

    if (root->type == NUMBER) {
        *result = root->value;
        return 0;
    }
    if (root->type == VARIABLE) {
        return find_trie(variables, root->name, result);
    }

    double left, right = 0;
    int status = calculate(root->left, variables, &left);
    if (status != 0) return status;

    if (root->right != NULL) {
        status = calculate(root->right, variables, &right);
        if (status != 0) return status;
    }

    double value = apply_operation(root->name, left, right);
    if (!isfinite(value)) return MATH_ERROR;

    *result = value;
    return 0;
}
