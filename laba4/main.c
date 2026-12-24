#include <stdio.h>
#include <stdlib.h>
#include "tree.h"

int main(void) {
    char *rpn = to_RPN("(x + xy) / y");
    Node *root = build_tree(rpn);
    free(rpn);
    if (root == NULL) return 1;

    Trie *variables = create_trie();
    if (variables == NULL) {
        free_tree(root);
        return MEMORY_ERROR;
    }

    double result;
    int status = insert_trie(variables, "x", 2);
    if (status == 0) status = insert_trie(variables, "xy", 10);
    if (status == 0) status = insert_trie(variables, "y", 3);
    if (status == 0) status = calculate(root, variables, &result);

    if (status == 0) printf("(x + xy) / y = %g\n", result);
    else if (status == VARIABLE_NOT_FOUND) puts("Variable not found");
    else if (status == MATH_ERROR) puts("Math error");

    free_trie(variables);
    free_tree(root);
    return status;
}
