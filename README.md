# Reversible Language Prototype

This repository contains a minimal prototype of a reversible programming language implemented in C++. The language is designed so that every computation can be run both **forward** and **backward**, preserving information and enabling reversible execution (inspired by Landauer and Bennett's work on reversible computation).

## Language Features

- **Statements**:
  - `identifier = expression;` — assign the value of an expression to a variable (forward and backward operations stored).
  - `swap a b;` — exchange the values of two variables (self-inverse).
  - `array name[size];` — declare a fixed-size integer array (elements initialized to 0).
  - `identifier[index] = expression;` or `identifier[index]` in expressions — read/write array elements.
    - reversible if/while constructs are now supported:
    ```
    if cond then
      ...statements...
    else
      ...statements...
    fi;

    while cond do
      ...statements...
    od;
    ```

- **Expressions**:
  - Integer literals (`42`)
  - Variables (`x`, `y`)
  - Array accesses (`a[3]`, `a[i]`)
  - Binary arithmetic: `+`, `-`, `*`, `/` (inverses are handled by interpreter history).
  - Relational comparisons `<`, `>`, `==` (result 1 or 0).

- **Reversibility**:
  - Every assignment stores the previous value in a history log.
  - Executing the program prints final variable values and then rewinds all changes to return to the initial state.

## Building the Project

Requires a C++17-compatible compiler (`g++`, `clang++`).

```sh
cd /Users/macbookpro/programming_language/reversible_cpp
make
```

The resulting executable is `reversible`.

## Usage

Create a source file with `.rev` extension. Example:

```rev
x = 1;
y = 2;
swap x y;
x = x + y;
```

Run the interpreter:

```sh
./reversible test.rev
```

Output:

```
y = 1
x = 3
-- reversing --
y = 0
x = 0
```

## Code Structure

- `lexer.{h,cpp}`: tokenizes input text.
- `parser.{h,cpp}`: recursive descent parser building an AST (`Program`, `AssignStmt`, `SwapStmt`, etc.).
  parser now understands arrays (`ArrayDeclStmt`, `ArrayAccessExpr`), relational operators, and pattern inclusion.
  parser now understands `IfStmt` and `WhileStmt`.
- `interpreter.{h,cpp}`: executes the AST, maintains variable state and history for reversal.
- `main.cpp`: reads source file, runs lexer/parser/interpreter.
- `Makefile`: build instructions.

## Extending the Language

To develop further:

1. **Grammar & AST**: add new constructs (conditionals, loops, functions).
  - arrays, relational operators, and pattern support are already implemented.
2. **Type system**: enforce linear/affine usage or reversible-only operations.
3. **Backend**: target reversible circuits or generate forward/backward code pairs.
4. **Tests**: add more examples and a test harness.

This repository already includes a simple test harness (`run_tests.sh`) and
several example programs (`test.rev`, `if.rev`, `while.rev`, `irrev.rev`). Run
`./run_tests.sh` to exercise the parser, interpreter, backend and semantic
checker.

### Data Structures & Algorithms

The language now provides a built-in integer array type with constant size.  You
can declare arrays with `array a[10];` and access elements using bracket
notation.  Relational expressions (`<`, `>`, `==`) allow loop conditions and
algorithmic code.  The accompanying test suite includes `array_test.rev`, which
demonstrates computing a sum and running a reversible bubble sort.  Patterns
(see below) can be used to embed common algorithms, such as the sort in
`patterns/bubble.rev`.

**Patterns** let you define reusable code fragments and insert them by name.
For example:

```rev
use pattern inc from "patterns/inc.rev";
// ...
inc; // expands to the contents of inc.rev
```

Patterns are a simple form of code synthesis inspired by Mason; they can be
combined with the `compute … uncompute` construct (uncomputation) to hide
temporary data and ensure reversibility.

This prototype serves as a foundation for experimenting with reversible computation concepts. 

---

Feel free to modify the code and grammar to explore more advanced reversible features!
 
## Real‑World Use Cases

While this toy language is primarily for research and education, reversible languages and
circuits have concrete applications today:

* **Low‑power computing** – data centers and embedded systems can reduce energy
  dissipation by using reversible logic, delaying or avoiding bit erasure as per
  Landauer’s principle. A reversible compiler could target custom hardware or
  FPGAs that implement reversible gates (CNOT, Toffoli, Fredkin) to run
  cryptographic algorithms, digital signal processing, or other hot loops with
  minimal heat generation.
* **Quantum computing** – quantum algorithms are inherently reversible; a
  classical reversible language can serve as a high‑level frontend for
  generating quantum circuits. Languages like Q# and Quil expose similar
  patterns, and the uncompute pattern used in this prototype is essential for
  cleaning ancilla qubits.
* **Debugging and undo** – in safety‑critical or safety‑aware systems, having a
  built‑in ability to run programs backwards simplifies rollback, checkpointing,
  and formal verification. Reversible semantics make it easier to prove
  correctness by symmetry.
* **Cryptographic primitives** – certain cryptographic constructions (hashing,
  permutation networks) can be more efficiently implemented with reversible
  operations, potentially reducing side‑channel leakage.

By exploring this prototype you get hands‑on experience with the core ideas that
drive these scenarios, even if the language itself isn’t production‑grade.