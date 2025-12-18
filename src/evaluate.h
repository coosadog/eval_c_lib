#ifndef EVALUATE_H
#define EVALUATE_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <limits.h>

// --- CORE TYPES ---

/**
 * @brief Function pointer type for looking up variable values.
 * * This function is implemented by the user of the library.
 * * @param var_name The C-style string name of the variable (e.g., "x", "rate").
 * @param user_data A context pointer passed from the user (optional, for state management).
 * @return The double value of the variable.
 */
typedef double (*VariableLookupFn)(const char* var_name, void* user_data);


// --- PUBLIC FUNCTION DECLARATIONS ---

/**
 * @brief Evaluates the mathematical expression.
 *
 * @param expression C-style string containing the math expression (e.g., "3 * (x + 5)").
 * @param lookup_fn Pointer to the function that the evaluator calls to find variable values.
 * @param user_data An optional context pointer passed back to the lookup_fn.
 * @param error_out Optional boolean pointer to signal if an error occurred during evaluation.
 * @return The result of the expression as a double. Returns NAN on error.
 */
double eval_calculate(
    const char* expression,
    VariableLookupFn lookup_fn,
    void* user_data,
    bool* error_out
    );


// ***************************************************************
// * IMPLEMENTATION (Conditional Inclusion)            *
// ***************************************************************

#ifdef EVALUATOR_IMPLEMENTATION

// --- INTERNAL CONTEXT STRUCTURE ---
typedef struct
{
    const char *expr_ptr;
    VariableLookupFn lookup_fn;
    void* user_data;
    bool *error_out;
} EvalContextInternal;

// --- INTERNAL FUNCTION PROTOTYPES ---
static double parse_expression(EvalContextInternal *ctx);
static double parse_term(EvalContextInternal *ctx);
static double parse_power(EvalContextInternal *ctx);
static double parse_factor(EvalContextInternal *ctx);
static double get_number(EvalContextInternal *ctx);
static void skip_whitespace(EvalContextInternal *ctx);
static double parse_function_call(EvalContextInternal *ctx);
static double parse_symbol(EvalContextInternal *ctx);

// --- MATH FUNCTIONS AND CONSTANTS ---
typedef double (*MathFunc)(double);
static const struct {
    const char *name;
    MathFunc func;
} math_functions[] = {
    {"sin", sin}, {"cos", cos}, {"tan", tan},
    {"log", log}, {"sqrt", sqrt}, {"exp", exp},
    {NULL, NULL}
};

static const struct {
    const char *name;
    double value;
} fixed_constants[] = {
    {"PI", 3.14159265358979323846},
    {"E", 2.71828182845904523536},
    {NULL, 0.0}
};

// --- IMPLEMENTATION ---

// Helper function to handle errors within the recursive descent
static double error_handler(EvalContextInternal *ctx, const char *msg)
{
    // Print the error (using fprintf to stderr)
    fprintf(stderr, "Evaluation Error at '%c': %s\n", *ctx->expr_ptr, msg);
    if (ctx->error_out != NULL)
        *ctx->error_out = true;
    return NAN;
}

static void skip_whitespace(EvalContextInternal *ctx)
{
    while (*ctx->expr_ptr != '\0' && isspace((unsigned char)*ctx->expr_ptr))
    {
        ctx->expr_ptr++;
    }
}

// Parses constants and calls the user's lookup function for variables
static double parse_symbol(EvalContextInternal *ctx)
{
    const char *name_start = ctx->expr_ptr;
    size_t name_len = 0;

    // 1. Identify the name (alphanumeric sequence)
    while (isalnum((unsigned char)ctx->expr_ptr[name_len]))
    {
        name_len++;
    }

    // Must have a valid identifier length
    if (name_len == 0)
    {
        return error_handler(ctx, "Expected symbol or number");
    }

    // 2. Look up the name in the fixed constant table (PI, E)
    for (int i = 0; fixed_constants[i].name != NULL; i++)
    {
        if (strncmp(name_start, fixed_constants[i].name, name_len) == 0 &&
            fixed_constants[i].name[name_len] == '\0')
        {
            ctx->expr_ptr += name_len;
            return fixed_constants[i].value;
        }
    }

    // 3. Look up the name using the user's lookup function (for custom variables)
    if (ctx->lookup_fn != NULL)
    {
        // Use a temporary buffer to null-terminate the variable name for the lookup function
        char name_buffer[32];
        size_t copy_len = (name_len < 32 ? name_len : 31);
        strncpy(name_buffer, name_start, copy_len);
        name_buffer[copy_len] = '\0';

        // Advance pointer *before* calling the function to ensure clean parsing
        ctx->expr_ptr += name_len;

        return ctx->lookup_fn(name_buffer, ctx->user_data);
    }

    // 4. Unknown Symbol (or missing lookup function)
    char err_msg[64];
    snprintf(err_msg, 64, "Unknown variable/constant: %.*s", (int)name_len, name_start);
    return error_handler(ctx, err_msg);
}

static double parse_function_call(EvalContextInternal *ctx)
{
    const char *start_ptr = ctx->expr_ptr;
    double arg;

    for (int i = 0; math_functions[i].name != NULL; i++)
    {
        size_t len = strlen(math_functions[i].name);

        if (strncmp(start_ptr, math_functions[i].name, len) == 0)
        {
            ctx->expr_ptr += len; // Advance the pointer past the function name
            skip_whitespace(ctx);

            if (*ctx->expr_ptr != '(')
                return error_handler(ctx, "Expected '(' after function name");
            ctx->expr_ptr++; // Consume '('

            // Recursively evaluate the function argument
            arg = parse_expression(ctx);

            skip_whitespace(ctx);
            if (*ctx->expr_ptr != ')')
                return error_handler(ctx, "Missing closing parenthesis ')' for function call");
            ctx->expr_ptr++; // Consume ')'

            // Execute the function
            return math_functions[i].func(arg);
        }
    }
    // If no function was found, return NAN to let parse_factor check for symbols/numbers.
    return NAN;
}

static double parse_power(EvalContextInternal *ctx)
{
    double result = parse_factor(ctx);
    if (isnan(result)) return NAN; // Early exit on error

    for (;;)
    {
        skip_whitespace(ctx);
        char op = *ctx->expr_ptr;

        if (op == '^')
        {
            ctx->expr_ptr++;
            double exponent = parse_factor(ctx);
            if (isnan(exponent)) return NAN; // Check for error in exponent

            // Handle domain error for pow, e.g., pow(-1, 0.5)
            if (result < 0 && fmod(exponent, 1.0) != 0.0)
            {
                return error_handler(ctx, "Domain error: Negative base raised to non-integer power");
            }

            result = pow(result, exponent);
        }
        else
        {
            break;
        }
    }
    return result;
}

static double parse_factor(EvalContextInternal *ctx)
{
    skip_whitespace(ctx);
    double result = 0.0;

    if (isalpha((unsigned char)*ctx->expr_ptr))
    {
        // 1. Try parsing as a function.
        double func_result = parse_function_call(ctx);

        // If func_result is NOT NaN, a function was executed.
        if (!isnan(func_result))
            return func_result;

        // 2. Try parsing as a symbol (constant or variable).
        return parse_symbol(ctx);
    }
    else if (*ctx->expr_ptr == '(')
    {
        ctx->expr_ptr++;
        result = parse_expression(ctx);
        if (isnan(result)) return NAN; // Propagate error

        skip_whitespace(ctx);
        if (*ctx->expr_ptr == ')')
        {
            ctx->expr_ptr++;
        }
        else
        {
            return error_handler(ctx, "Missing closing parenthesis ')'");
        }
    }
    else if (isdigit((unsigned char)*ctx->expr_ptr) || *ctx->expr_ptr == '.')
    {
        result = get_number(ctx);
        if (isnan(result)) return NAN; // Propagate error
    }
    else if (*ctx->expr_ptr == '-')
    {
        ctx->expr_ptr++;
        result = -parse_factor(ctx);
        if (isnan(result)) return NAN; // Propagate error
    }
    else
    {
        return error_handler(ctx, "Unexpected character in factor");
    }

    return result;
}

static double parse_term(EvalContextInternal *ctx)
{
    double result = parse_power(ctx);
    if (isnan(result)) return NAN; // Propagate error

    for (;;)
    {
        skip_whitespace(ctx);
        char op = *ctx->expr_ptr;

        if (op == '*' || op == '/' || op == '%')
        {
            ctx->expr_ptr++;
            double next_factor = parse_power(ctx);
            if (isnan(next_factor)) return NAN; // Propagate error

            if (op == '*')
            {
                result *= next_factor;
            }
            else if (op == '/') // Division
            {
                if (next_factor == 0.0)
                {
                    return error_handler(ctx, "Division by zero");
                }
                result /= next_factor;
            }
            else // op == '%' (Modulo)
            {
                if (next_factor == 0.0)
                {
                    return error_handler(ctx, "Modulo by zero");
                }
                result = fmod(result, next_factor);
            }
        }
        else
        {
            break;
        }
    }
    return result;
}

static double parse_expression(EvalContextInternal *ctx)
{
    double result = parse_term(ctx);
    if (isnan(result)) return NAN; // Propagate error

    for (;;)
    {
        skip_whitespace(ctx);
        char op = *ctx->expr_ptr;

        if (op == '+' || op == '-')
        {
            ctx->expr_ptr++;
            double next_term = parse_term(ctx);
            if (isnan(next_term)) return NAN; // Propagate error

            if (op == '+')
            {
                result += next_term;
            }
            else // op == '-'
            {
                result -= next_term;
            }
        }
        else
        {
            break;
        }
    }
    return result;
}

static double get_number(EvalContextInternal *ctx)
{
    char *end_ptr;
    // strtod handles scientific notation, decimals, and leading signs
    double value = strtod(ctx->expr_ptr, &end_ptr);

    // Check if strtod consumed any characters (indicating success)
    if (end_ptr == ctx->expr_ptr)
    {
        return error_handler(ctx, "Invalid number format or missing factor");
    }

    ctx->expr_ptr = end_ptr;
    return value;
}


// --- PUBLIC INTERFACE IMPLEMENTATION ---

double eval_calculate(
    const char* expression,
    VariableLookupFn lookup_fn,
    void* user_data,
    bool* error_out
    )
{
    // Initialize the internal context structure
    EvalContextInternal ctx = {
        .expr_ptr = expression,
        .lookup_fn = lookup_fn,
        .user_data = user_data,
        .error_out = error_out
    };

    // Reset error flag if provided
    if (error_out != NULL)
        *error_out = false;

    // 1. Start the recursive descent parsing
    double result = parse_expression(&ctx);

    // 2. Error Check: If parsing returned an error (NAN), return immediately
    if (isnan(result))
        return NAN;

    // 3. Final check for junk characters after the expression
    skip_whitespace(&ctx);
    if (*ctx.expr_ptr != '\0')
    {
        return error_handler(&ctx, "Unexpected characters after expression completion");
    }

    return result;
}
#endif // EVALUATOR_IMPLEMENTATION

#endif // EVALUATE_H
