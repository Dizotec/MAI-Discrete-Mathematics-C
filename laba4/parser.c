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

static const char letters[] = "abcdefghijklmnopqrstuvwxyz";

static const char *function_name(const char *start, size_t length) {
    static char *names[] = {"sin", "cos", "tg", "ctg", "ln", "log", NULL};
    for (int i = 0; names[i]; i++) {
        if (strlen(names[i]) == length && !strncmp(start, names[i], length)) return names[i];
    }
    return NULL;
}

static char *free_rpn_buffers(char *result, const char **stack) {
    free(stack);
    free(result);
    return NULL;
}

char *to_RPN(const char *formula) {
    if (!formula) return NULL;

    size_t capacity = strlen(formula) + 1;
    char *result = malloc(2 * capacity);
    const char **stack = malloc(capacity * sizeof(*stack));
    if (!result || !stack) return free_rpn_buffers(result, stack);

    size_t count = 0, written = 0;
    int need_operand = 1;
    const char *c = formula;

    while (1) {
        while (isspace((unsigned char)*c)) c++;

        if (need_operand) {
            if (!*c) return free_rpn_buffers(result, stack);
            int variable_only = count && *stack[count - 1] == '`';
            if (!variable_only && strchr("(~#-", *c)) {
                stack[count++] = *c == '-' ? "~" : c;
                c++;
                continue;
            }

            const char *start = c;
            if (!variable_only && (isdigit((unsigned char)*c) || *c == '.')) {
                char *end;
                strtod(c, &end);
                if (end == c) return free_rpn_buffers(result, stack);
                c = end;
            }
            else if (!variable_only && strncmp(c, "c_pi", 4) == 0) c += 4;
            else if (!variable_only && strncmp(c, "c_e", 3) == 0) c += 3;
            else {
                size_t length = strspn(c, letters);
                if (!length) return free_rpn_buffers(result, stack);
                const char *name = function_name(c, length);
                c += length;
                if (name) {
                    while (isspace((unsigned char)*c)) c++;
                    if (variable_only || *c != '(') return free_rpn_buffers(result, stack);
                    stack[count++] = name;
                    c++;
                    continue;
                }
            }

            while (start < c) result[written++] = *start++;
            result[written++] = ' ';
            if (variable_only) {
                result[written++] = *stack[--count];
                result[written++] = ' ';
            }
            need_operand = 0;
            continue;
        }

        int current = priority(*c);
        while (count > 0) {
            int top = priority(*stack[count - 1]);
            if (!top || top < current || (*c == '^' && top == current)) break;
            result[written++] = *stack[--count];
            result[written++] = ' ';
        }

        if (!*c) break;
        need_operand = *c != ')';
        if (*c == ')' || *c == ',') {
            if (count == 0) return free_rpn_buffers(result, stack);
            const char *top = stack[--count];
            if (*c == ',') {
                if (strcmp(top, "log") != 0) return free_rpn_buffers(result, stack);
                stack[count++] = ",";
            }
            else if (*top != '(') {
                if (strcmp(top, "log") == 0) return free_rpn_buffers(result, stack);
                if (*top == ',') top = "log";
                while (*top) result[written++] = *top++;
                result[written++] = ' ';
            }
        }
        else {
            if (!strchr("+-*/^`", *c)) return free_rpn_buffers(result, stack);
            stack[count++] = c;
        }
        c++;
    }

    if (count != 0) return free_rpn_buffers(result, stack);
    result[written - 1] = '\0';
    free(stack);
    return result;

}

static Node *free_tree_stack(Node **stack, size_t count, char *copy) {
    while (count) free_tree(stack[--count]);
    free(stack);
    free(copy);
    return NULL;
}

Node *build_tree(const char *rpn) {
    if (!rpn) return NULL;

    size_t capacity = strlen(rpn) + 1, count = 0;
    char *copy = malloc(capacity);
    Node **stack = malloc(capacity * sizeof(*stack));
    Node *root = NULL;
    if (!copy || !stack) return free_tree_stack(stack, count, copy);

    strcpy(copy, rpn);
    const char *spaces = " \t\r\n";
    for (char *token = strtok(copy, spaces); token; token = strtok(NULL, spaces)) {  
        Node *node;
        size_t length = strlen(token);
        size_t args = 0;
        if (length == 1 && priority(*token)) args = (*token == '~' || *token == '#') ? 1 : 2;
        else if (function_name(token, length)) args = strcmp(token, "log") == 0 ? 2 : 1;

        if (args) {
            if (count < args) return free_tree_stack(stack, count, copy);
            Node *left = stack[count - args];
            Node *right = args == 2 ? stack[count - 1] : NULL;
            if (*token == '`' && right->type != VARIABLE) return free_tree_stack(stack, count, copy);
            node = create_node(OPERATION, 0, token, left, right);
        }
        else if (!strcmp(token, "c_pi")) node = create_node(NUMBER, acos(-1.0), token, NULL, NULL);
        else if (!strcmp(token, "c_e")) node = create_node(NUMBER, exp(1.0), token, NULL, NULL);
        else if (strspn(token, letters) == length) node = create_node(VARIABLE, 0, token, NULL, NULL);
        else {
            char *end;
            double value = strtod(token, &end);
            if (*end || !isfinite(value)) return free_tree_stack(stack, count, copy);
            node = create_node(NUMBER, value, NULL, NULL, NULL);
        }
        if (!node) return free_tree_stack(stack, count, copy);
        count -= args;
        stack[count++] = node;
    }
    if (count == 1) root = stack[--count];

    while (count) free_tree(stack[--count]);
    free(stack);
    free(copy);
    return simplify_tree(root);
}

Node *parse_expression(const char *formula) {
    char *rpn = to_RPN(formula);
    Node *root = build_tree(rpn);
    free(rpn);
    return root;
}
