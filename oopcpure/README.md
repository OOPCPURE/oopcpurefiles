# oopcpurefiles

Files of the OOPCpure standard: object-oriented programming for pure C (ISO C17), for
embedded firmware. Maintained by OOPCpure Laboratories. Zlib license (see `LICENSE`).

The rules these files follow are written as an Internet-Draft, *Object-Oriented
Programming Standard for Pure C* (`draft-oopcpure-oop-c`).

This repository is published in parts. Part 1 is the reference runtime.

## Contents

| Path | What it holds |
|---|---|
| `oopcpure/runtime/` | The reference runtime: `RFC_OOP_C.h`, `DataTypeLib.h`, `ExecManagerClass.h`, `ExecManagerClass.c`. |

Coming next: the conformance suite and the starter examples.

## What is not here

The runtime calls one memory primitive, `Setmem(dest, length, value)`, declared in
`oopcpure/runtime/DataTypeLib.h`. Providing it is the job of an implementation, so it is
not part of this repository. To link the runtime, supply a function with that signature
that sets `length` bytes at `dest` to `value`.

## Compile check

The runtime source compiles on its own with a C17 compiler:

```sh
cc -std=c17 -Wall -Wextra -c -Ioopcpure/runtime oopcpure/runtime/ExecManagerClass.c
```

## Contact

contact@oopcpure.com
