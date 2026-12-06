#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
int create_table(int count ,char  seen_letters[count+1] ,char converted_formula[256]);
int pdnf_pcnf(int count ,char  seen_letters[count+1] ,char converted_formula[256]);
int fictitious_vars(int count ,char  seen_letters[count+1] ,char converted_formula[256]);
int polynomial(int count ,char  seen_letters[count+1] ,char converted_formula[256]);
char *  to_RPN( char formula[256]);
int parser(const char *path) {
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return 1;
    }

    char *formula = malloc(256);
    if (formula == NULL) {
        fclose(file);
        return 1;
    }
    if (fgets(formula, 256, file) == NULL) {
        free(formula);
        fclose(file);
        return 1;
    }
    printf("There is your test -> %s\n", formula );   
    // регистр  
    for (char* i = formula ; *i != '\0';i++){
        *i = tolower(*i);
    }
    // определение найденных переменных 
    int seen[26] = {0};
    int count = 0 ;
    for (char* i = formula ; *i != '\0';i++){
        if( isalpha(*i)) {
            int index = *i - 'a';
            
            if (seen[index]==0) {
            count ++;
            seen[index]=1;
            }
        }
    }
    printf("letters encountered: %d\n", count);
    char *seen_letters = malloc(count+1);
    if (seen_letters == NULL) {
        free(formula);
        fclose(file);
        return 1;
    }
    int k = 0; 
    for (int i = 0 ; i < 26; i++){
        if (seen[i] == 1){
            seen_letters[k] =  'a' +  i;
            k++;
        }
    }
    seen_letters[k] = '\0';
    // ОПН
    char * converted_formula = to_RPN( formula);
    fclose(file);
    if (converted_formula == NULL) {
        free(formula);
        free(seen_letters);
        return 1;
    }
    int status = create_table(count, seen_letters, converted_formula)
        || pdnf_pcnf(count, seen_letters, converted_formula)
        || fictitious_vars(count, seen_letters, converted_formula)
        || polynomial(count, seen_letters, converted_formula);
    free(converted_formula);
    free(seen_letters);
    free(formula);
    return status;
}
