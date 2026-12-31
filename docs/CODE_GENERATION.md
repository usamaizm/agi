# Code generation

`code_generation.c` is the generated-program substrate. It is
implemented and unit-tested (`tests/test_codegen.c`); it has no
production caller yet, and nothing here emits or executes native
code.

## Stage 1: IR and interpreter

Generated programs are arrays of enumerated instructions over a float
stack (`CodegenProgram`). The capability list is empty: no file I/O,
no network, no process control, no native code emission, no
executable memory. A program can compute, read accumulators,
query/assert knowledge-graph triples, and emit output values —
nothing else.

Every program carries an `experiment_id` referencing its
experiment record. `codegen_interpret()` refuses programs without
one: no record, no run. Interpretation is step-budgeted; division by
zero and non-finite results are errors, never faked values.

## Builder primitives

`codegen_program_add_constant()`, `codegen_program_add_string()`, and
`codegen_program_append()` build programs with checked arguments
instead of hand-filled arrays. Constants and strings are
deduplicated (constants by exact bit pattern). Jump targets may name
a future instruction while building; `codegen_validate()` remains
the final authority. Failures leave the program untouched.

## Stage 2a: bounded arithmetic program search

`codegen_search_arithmetic()` synthesizes a program from
caller-supplied input/output examples. The search space is stack
programs (RPN) over `LOAD_INPUT` terminals, caller-supplied
constants, and a masked subset of `ADD`, `SUB`, `MUL`, `DIV`, `NEG`,
and `CMP_LT`. Side-effecting ops (`ACC_READ`, `KG_QUERY`,
`KG_ASSERT`) are not in the space, so searching has no side effects
and does not touch module counters.

Candidates are enumerated by increasing body length, then
lexicographically (inputs, constants, then ops in mask-bit order),
under an explicit candidate budget. The first fit is therefore the
shortest, and identical inputs give identical programs and stats.
A found body is emitted with `EMIT` + `HALT` appended and only the
constants it actually uses. Division by zero or a non-finite
intermediate fails that candidate, not the search. The
`experiment_id` gate applies exactly as in interpretation.

Return contract: `AGI_OK` with the program filled on a fit;
`AGI_ERR_NOT_FOUND` when the space or the budget is exhausted (the
output program is untouched and the stats distinguish the two);
`AGI_ERR_INVALID` on bad arguments (output and stats untouched).

Fitting the supplied examples is not proof of generalization.
Held-out evaluation — judging a synthesized program on cases it was
not fitted to, with abstentions counted — remains the caller's
responsibility, as does recording the experiment.

## Not yet

Native code generation and assembly emission are later stages and
need explicit approval for the capability itself. The
compiler/compile/compiling trio that this module is meant to absorb
is still present; retiring it needs maintainer approval.
