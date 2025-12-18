# minimal-c-evaluator

A small, fast, and thread-safe **header-only C library** for evaluating mathematical expressions.

This library is designed for performance and flexibility. It uses a user-defined callback function (`VariableLookupFn`) to resolve variables, completely decoupling the evaluator from your application's state management.

## Features

* **Pure C99:** No C++ dependencies are required (though it integrates easily with C++).
* **Header-Only:** Drop the single `evaluator.h` file into your project.
* **Thread-Safe:** No global state is used; all context is passed via a local structure.
* **Extensible Variables:** Supports user-defined variables/symbols (e.g., `x`, `rate`) resolved via a callback.
* **Built-in Constants:** Supports `PI` and `E`.
* **Standard Functions:** Supports `sin()`, `cos()`, `tan()`, `log()`, `sqrt()`, `exp()`.
* **Full Operator Set:** `+`, `-`, `*`, `/`, `%` (modulo), and `^` (power).

## Usage Guide (How to Integrate)

### 1. Include the Library

The library must be compiled as a header-only implementation. In **exactly one** of your source files (e.g., `main.c`), define the macro before the include:

```c
// main.c
#define EVALUATOR_IMPLEMENTATION 
#include "src/evaluator.h" // Assuming evaluator.h is in a 'src' directory

