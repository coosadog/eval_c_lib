// main.c
// --- 1. Activate the implementation here, and ONLY here! ---
#define EVALUATOR_IMPLEMENTATION
#include "evaluate.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

// --- USER-DEFINED VARIABLE STORAGE ---
// This is your application's data structure, which the evaluator will access.
#define MAX_APP_VARS 10
typedef struct {
    char name[32];
    double value;
} AppVariable;

static AppVariable app_variables[MAX_APP_VARS];
static int app_var_count = 0;


/**
 * @brief Searches the local variable table and returns the value.
 * * This function matches the VariableLookupFn signature.
 * * This is the glue between your application's data and the evaluator.
 */
double my_variable_lookup(const char* var_name, void* user_data)
{
    // The user_data pointer is ignored here, but could point to state.

    for (int i = 0; i < app_var_count; i++)
    {
        if (strcmp(var_name, app_variables[i].name) == 0)
        {
            return app_variables[i].value;
        }
    }

    // Default behavior for an unknown variable: return 0.0
    fprintf(stderr, "Warning: Variable '%s' not found. Assuming value is 0.0.\n", var_name);
    return 0.0;
}

/**
 * @brief Helper function to set a variable in the local storage.
 */
void set_app_variable(const char* name, double value)
{
    if (app_var_count >= MAX_APP_VARS)
    {
        fprintf(stderr, "Error: Variable storage is full.\n");
        return;
    }

    // Check if variable already exists (simple update mechanism)
    for (int i = 0; i < app_var_count; i++)
    {
        if (strcmp(name, app_variables[i].name) == 0)
        {
            app_variables[i].value = value;
            return;
        }
    }

    // Add new variable
    strncpy(app_variables[app_var_count].name, name, 31);
    app_variables[app_var_count].name[31] = '\0';
    app_variables[app_var_count].value = value;
    app_var_count++;
}


// --- MAIN TEST FUNCTION ---

int main()
{
    printf("--- Minimal C Evaluator Library Test ---\n\n");

    // 1. Setup variables in the application's storage
    set_app_variable("width", 50.0);
    set_app_variable("rate", 1.5);
    set_app_variable("offset", 10.0);

    printf("Defined Variables:\n");
    printf("  width = %.2lf\n", 50.0);
    printf("  rate = %.2lf\n", 1.5);
    printf("  offset = %.2lf\n\n", 10.0);

    // 2. Define test expressions
    const char *tests[] = {
        "width * rate + offset",                  // 50 * 1.5 + 10 = 85.0
        "PI * (width / 2.0)^2",                   // PI * 25^2 = 1963.49
        "sin(PI/2) + log(E)",                     // sin(90deg) + ln(E) = 1.0 + 1.0 = 2.0
        "100 / (width - 50)",                     // Division by zero error
        "rate * (10 + 2)",                        // 1.5 * 12 = 18.0
        "10 + sin(1.0 + rate)",                    // Syntax error (missing parenthesis)
        NULL
    };

    printf("--- Running Tests ---\n");

    for (int i = 0; tests[i] != NULL; i++)
    {
        const char *expr = tests[i];
        bool error_flag = false;
        double result = NAN; // Initialize to NAN

        // --- CORE CALL TO THE LIBRARY ---
        // Pass the expression, the lookup function, a NULL context, and the error flag
        result = eval_calculate(expr, my_variable_lookup, NULL, &error_flag);

        printf("Expression: %s\n", expr);

        if (error_flag)
        {
            // The library prints the detailed error to stderr, we report the status here.
            printf("Status: **ERROR** (Result: NAN)\n\n");
        }
        else
        {
            printf("Result: %.4lf\n\n", result);
        }
    }

    return 0;
}
