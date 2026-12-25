#include <math.h>
#include <stdio.h>
#include "tree.h"

static int taylor(const Node *root, double *a, int count) {
    Node *d = NULL;
    double factorial = 1;
    int status = value_at(root, "x", 0, &a[0]);
    for (int i = 1; i < count && !status; i++) {
        Node *next = differentiate(i == 1 ? root : d, "x");
        free_tree(d);
        if (!next) return MEMORY_ERROR;
        d = next;
        factorial *= i;
        status = value_at(d, "x", 0, &a[i]);
        if (!status) a[i] /= factorial;
    }
    free_tree(d);
    return status;
}

static int coefficients(const Node *root, int task, double *a) {
    if (task != 22 && task != 23 && task != 27) return taylor(root, a, 7);

    double top[8], bottom[8];
    int status = taylor(root->left, top, 8);
    if (!status) status = taylor(root->right, bottom, 8);
    if (status) return status;
    if (top[0] != 0 || bottom[0] != 0 || bottom[1] == 0) return MATH_ERROR;

    for (int n = 0; n < 7; n++) {
        a[n] = top[n + 1];
        for (int j = 1; j <= n; j++) a[n] -= bottom[j + 1] * a[n - j];
        a[n] /= bottom[1];
    }
    return 0;
}

static int validate(void) {
    const struct {
        const char *formula;
        int exponential;
        double expected[7];
    } tasks[] = {
        {"x/(1-x-x^2)",            0, {0, 1, 1, 2, 3, 5, 8}},
        {"(1-(1-4*x)^0.5)/(2*x)",  0, {1, 1, 2, 5, 14, 42, 132}},
        {"x/(c_e^x-1)",            1, {1, -0.5, 1.0/6, 0, -1.0/30, 0, 1.0/42}},
        {"-ln(1-x)/(1-x)",         0, {0, 1, 1.5, 11.0/6, 25.0/12, 137.0/60, 49.0/20}},
        {"c_e^(c_e^x-1)",          1, {1, 1, 2, 5, 15, 52, 203}},
        {"(1+sin(x))/cos(x)",      1, {1, 1, 1, 2, 5, 16, 61}},
        {"x/ln(1+x)",              1, {1, 0.5, -1.0/6, 0.25, -19.0/30, 2.25, -863.0/84}},
        {"1/(1-4*x)^0.5",          0, {1, 2, 6, 20, 70, 252, 924}},
        {"c_e^(cos(sin(x))-1)",    1, {1, 0, -1, 0, 8, 0, -127}},
        {"c_e^(-x)/(1-x)",         1, {1, 0, 1, 2, 9, 44, 265}}
    };

    int failed = 0;
    for (int i = 0; i < 10; i++) {
        int task = 21 + i;
        Node *root = parse_expression(tasks[i].formula);
        if (!root) return MEMORY_ERROR;
        double a[7];
        int status = coefficients(root, task, a);
        free_tree(root);
        if (status) return status;

        int ok = 1;
        double factorial = 1;
        printf("%d:", task);
        for (int n = 0; n < 7; n++) {
            if (n > 0) factorial *= n;
            if (tasks[i].exponential) a[n] *= factorial;
            if (!isfinite(a[n]) || fabs(a[n] - tasks[i].expected[n]) > 1e-9) ok = 0;
            printf(" %.8g", fabs(a[n]) < 1e-12 ? 0.0 : a[n]);
        }
        puts(ok ? "  OK" : "  FAIL");
        if (!ok) failed++;
    }
    return failed ? MATH_ERROR : 0;
}

static void print_expression(const Node *node) {
    if (node->type == NUMBER) {
        printf("%.5g", node->value);
    }
    else if (node->type == VARIABLE) {
        printf("%s", node->name);
    }
    else if (node->right) {
        if (node->name[0] == 'l') {
            printf("%s(", node->name);
            print_expression(node->left);
            printf(", ");
            print_expression(node->right);
        } 
        else {
            printf("(");
            print_expression(node->left);
            printf(" %s ", node->name);
            print_expression(node->right);
        }
        printf(")");
    } else {
        printf("%s(", node->name[0] == '~' ? "-" : node->name[0] == '#' ? "1/" : node->name);
        print_expression(node->left);
        printf(")");
    }
}

int main(void) {
    int status = validate();
    if (status) return status;
    
    const char *formula = "(x + xy) / y";
    Node *root = parse_expression(formula);
    if (!root) return INVALID_ARGUMENT;
    Trie *variables = create_trie();
    double result;
    status = variables ? insert_trie(variables, "x", 2) : MEMORY_ERROR;
    if (!status) status = insert_trie(variables, "xy", 10);
    if (!status) status = insert_trie(variables, "y", 3);
    if (!status) status = calculate(root, variables, &result);
    free_trie(variables);
    free_tree(root);
    if (!status) printf("%s = %g\n", formula, result);
    else if (status == VARIABLE_NOT_FOUND) puts("Variable not found");
    else if (status == MATH_ERROR) puts("Math error");
    if (status) return status;

    for (int k = 1; k <= 3; k++) {
        status = dzeta_even(k, 1e-10, &result);
        if (status) return status;
        printf("dzeta(%d) = %.12f\n", 2 * k, result);
    }

    status = dzeta_three(1e-10, &result);
    if (status) return status;
    printf("dzeta(3) = %.12f\n", result);
    return 0;
}
