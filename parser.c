#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define MAX_EXP_LENTH 256

// performs arithmetic opertions of given expression 
double expressionParser(char exp[MAX_EXP_LENTH]){
    char operators[] = "+*/-";
    int exp_len = strlen(exp);
    
    // Remove trailing newline if present
    if (exp_len > 0 && exp[exp_len - 1] == '\n') {
        exp[exp_len - 1] = '\0';
        exp_len--;
    }

    int op_count = 0;
    int token_count = 0;
    int last_split_index = 0;
    int split_index[MAX_EXP_LENTH]; 
    char **splits = NULL;

    // counts the number of operators in expression 
    for (int i=0; i<exp_len; i++){
        for (int j=0; j<strlen(operators); j++){
            if (exp[i] == operators[j]){
                split_index[op_count] = i;
                op_count++;
            }
        }
    }

    // separates tokens into individual elememts and store in array dynamically
    for (int i=0; i<=exp_len; i++){
        if (exp[i] == '+' || exp[i] == '-' || exp[i] == '*' || exp[i] == '/' || exp[i] == '\0'){
            int token_len = i - last_split_index;
            if (token_len > 0){
                splits = realloc(splits, (token_count + 1) * sizeof(char*));
                splits[token_count] = malloc((token_len + 1) * sizeof(char));
                strncpy(splits[token_count], &exp[last_split_index], token_len);
                splits[token_count][token_len] = '\0';
                token_count++;
            }
            last_split_index = i + 1;
        }
    }

    // converts pointer values to double 
    double values[MAX_EXP_LENTH];
    for (int i=0; i<token_count; i++){
        values[i] = atof(splits[i]);
    }


    // storing actual operator values
    char ops[MAX_EXP_LENTH];
    for (int i=0; i<op_count; i++){
        ops[i] = exp[split_index[i]];
    }

    // Actual Arithmetic according to operator precedence
    // level 1 ( / and * )
    for (int i=0; i<op_count; i++){
        if (ops[i] == '*' || ops[i] == '/'){
            if (ops[i] == '*'){
                values[i] = values[i] * values[i + 1];
            } else {
                values[i] = values[i] / values[i + 1];
            }

            // Shift numbers left to fill the gap left by values[i+1]
            for (int k = i + 1; k < token_count - 1; k++) {
                values[k] = values[k + 1];
            }
            // Shift remaining operators left
            for (int k = i; k < op_count - 1; k++) {
                ops[k] = ops[k + 1];
            }
            token_count--;
            op_count--;
            i--;
        }
    }
    
    // level 2 ( + and - )
    for (int i=0; i<op_count; i++){
        if (ops[i] == '+' || ops[i] == '-'){
            if (ops[i] == '+'){
                values[i] = values[i] + values[i + 1];
            } else {
                values[i] = values[i] - values[i + 1];
            }

            // Shift numbers left to fill the gap left by values[i+1]
            for (int k = i + 1; k < token_count - 1; k++) {
                values[k] = values[k + 1];
            }
            // Shift remaining operators left
            for (int k = i; k < op_count - 1; k++) {
                ops[k] = ops[k + 1];
            }
            token_count--;
            op_count--;
            i--;
        }
    }

    // --- Cleanup Memory ---
    for (int i = 0; i < token_count; i++) {
        free(splits[i]);
    }
    free(splits);

    return values[0];
}


// // ---------- TEST BLOCK ----------
// int main(int argc, char* argv[]){
//     char* arr = argv[1];
//     printf("%f\n", expressionParser(arr));
//     return 0;
// }
