#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "tree.h"

static int priority(char c) {
    switch (c) {
        case '+': case '-': return 1;
        case '*': case '/': return 2;
        case '`': return 3;
        case '~': case '#': case '^': return 4;
        default: return 0;
    }
}

static const char *function_name(const char *start, size_t length) {
    const char *functions[] = {"sin", "cos", "tg", "ctg", "ln", "log", NULL};
    for (int i = 0; functions[i] != NULL; i++) {
        if (strlen(functions[i]) == length && strncmp(start, functions[i], length) == 0) {
            return functions[i];
        }
    }
    return NULL;
}

char *to_RPN(const char *formula) {
    if (formula == NULL) return NULL;

    size_t capacity = strlen(formula) + 1;
    char *result = malloc(2 * capacity);
    const char **operation_stack = malloc(capacity * sizeof(*operation_stack));
    if (result == NULL || operation_stack == NULL) goto error;

    size_t count = 0, written = 0;
    int need_operand = 1;
    const char *c = formula;

    while (1) {
        while (isspace((unsigned char)*c)) c++;

        if (need_operand) {
            if (*c == '\0') goto error;
            int variable_only = count > 0 && *operation_stack[count - 1] == '`';
            if (!variable_only && strchr("(~#-", *c)) {
                operation_stack[count++] = *c == '-' ? "~" : c;
                c++;
                continue;
            }

            const char *start = c;
            if (!variable_only && (isdigit((unsigned char)*c) || *c == '.')) {
                char *end;
                strtod(c, &end);
                if (end == c) goto error;
                c = end;
            }
            else if (!variable_only && strncmp(c, "c_pi", 4) == 0) c += 4;
            else if (!variable_only && strncmp(c, "c_e", 3) == 0) c += 3;
            else if (*c >= 'a' && *c <= 'z') {
                while (*c >= 'a' && *c <= 'z') c++;
                size_t length = c - start;
                const char *name = function_name(start, length);
                if (name != NULL) {
                    while (isspace((unsigned char)*c)) c++;
                    if (variable_only || *c != '(') goto error;
                    operation_stack[count++] = name;
                    c++;
                    continue;
                }
            }
            else goto error;

            while (start < c) result[written++] = *start++;
            result[written++] = ' ';
            if (variable_only) {
                result[written++] = *operation_stack[--count];
                result[written++] = ' ';
            }
            need_operand = 0;
            continue;
        }

        while (count > 0) {
            int top = priority(*operation_stack[count - 1]);
            if (top == 0 || top < priority(*c)) break;
            if (*c == '^' && top == priority(*c)) break;
            result[written++] = *operation_stack[--count];
            result[written++] = ' ';
        }

        if (*c == '\0') break;
        if (*c == ')' || *c == ',') {
            if (count == 0) goto error;
            const char *top = operation_stack[--count];
            if (*c == ',') {
                if (strcmp(top, "log") != 0) goto error;
                operation_stack[count++] = ",";
                need_operand = 1;
            }
            else if (*top != '(') {
                if (strcmp(top, "log") == 0) goto error;
                if (*top == ',') top = "log";
                while (*top) result[written++] = *top++;
                result[written++] = ' ';
            }
        }
        else {
            if (!strchr("+-*/^`", *c)) goto error;
            operation_stack[count++] = c;
            need_operand = 1;
        }
        c++;
    }

    if (count != 0) goto error;
    result[written - 1] = '\0';
    free(operation_stack);
    return result;

error:
    free(operation_stack);
    free(result);
    return NULL;
}

Node *build_tree(const char *rpn) {
    if (rpn == NULL) return NULL;

    size_t capacity = strlen(rpn) + 1;
    size_t count = 0;
    char *copy = malloc(capacity);
    Node **stack = calloc(capacity, sizeof(Node *));
    if (copy == NULL || stack == NULL) goto error;

    strcpy(copy, rpn);
    const char *spaces = " \t\r\n";
    for (char *token = strtok(copy, spaces); token != NULL; token = strtok(NULL, spaces)) {
        Node *node;
        size_t length = strlen(token);
        size_t args = 0;

        if (length == 1 && priority(*token)) {
            args = (*token == '~' || *token == '#') ? 1 : 2;
        }
        else if (function_name(token, length)) {
            args = strcmp(token, "log") == 0 ? 2 : 1;
        }

        if (args > 0) {
            if (count < args) goto error;
            Node *left = stack[count - args];
            Node *right = args == 2 ? stack[count - 1] : NULL;
            if (*token == '`' && right->type != VARIABLE) goto error;
            node = create_node(OPERATION, 0, token, left, right);
        }
        else if (strcmp(token, "c_pi") == 0) {
            node = create_node(NUMBER, acos(-1.0), token, NULL, NULL);
        }
        else if (strcmp(token, "c_e") == 0) {
            node = create_node(NUMBER, exp(1.0), token, NULL, NULL);
        }
        else if (strspn(token, "abcdefghijklmnopqrstuvwxyz") == length) {
            node = create_node(VARIABLE, 0, token, NULL, NULL);
        }
        else {
            char *end;
            double value = strtod(token, &end);
            if (*end != '\0' || !isfinite(value)) goto error;
            node = create_node(NUMBER, value, NULL, NULL, NULL);
        }

        if (node == NULL) goto error;
        count -= args;
        stack[count++] = node;
    }

    if (count != 1) goto error;
    Node *root = stack[0];
    free(stack);
    free(copy);
    return simplify_tree(root);

error:
    while (count > 0) free_tree(stack[--count]);
    free(stack);
    free(copy);
    return NULL;
}
