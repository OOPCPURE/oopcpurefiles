<!-- SPDX-License-Identifier: Zlib -->
# OOPCpure

Object-oriented programming in plain C17. A class is a `struct` whose first field is the base
`ExecManagerClass`, declared and created with the macros of `RFC_OOP_C.h`. The runtime is four files.

Guide, tutorial and map of the concepts: the **Guide** page of the OOPCpure site (`/guide`).

## Layout

| Folder | Content |
|---|---|
| `runtime/` | `RFC_OOP_C.h`, `DataTypeLib.h`, `ExecManagerClass.h`, `ExecManagerClass.c`: the whole runtime |
| `libvnd/` | LibVnd: libc-free memory and string functions (`Mem*`, `Setmem*`, `Str*`), the classes `Class_DinMem`, `Class_QuickSort`, `Class_BinarySearch`, `ExecManager.{c,h}`, and the test suite in `libvnd/test/` |
| `examples/` | Five conformant classes (`Class_Counter`, `Class_Sensor`, `Class_SensorNameTest`, `Class_TempProbe`, `Class_Ui`) and the driver `test_counter.c` |
| `oopcpure/runtime/` | A second copy of the runtime, identical to `runtime/` |

`ExecManagerClass.c` calls `Setmem`, which is in `libvnd/`.

## Build and run the Counter example

From this folder, with a C17 compiler (run with GCC 15.2.0 on Linux, 2026-12-20):

```sh
gcc -std=c17 -Wall -I runtime -I examples -I libvnd \
    examples/Class_Counter.c examples/test_counter.c \
    runtime/ExecManagerClass.c libvnd/Setmem.c -o counter
./counter
```

The compile prints no warnings, the program exits with status 0 and prints `RESULT: all passed`.

## Run the LibVnd test suite

LibVnd targets 32-bit MCUs, so the test is built at that width (`-m32`; on Ubuntu:
`sudo apt install gcc-multilib`). The exact commands are in the How-to of the Guide page.
The last line is `== RESULT: 5529 passed, 0 failed ==`.

## The states of a class

`ExecManagerClass` holds the state of every object: `CREATED`, `PREPARED`, `RUNNING`, `STOPPED`,
`FAILED`. `Run` starts only from `PREPARED`, `Stop` only from `RUNNING`; `Prepare` and `Fail` work from
any state.

## Licence and notices

- Zlib, see `LICENSE` of this repository. Each file carries `SPDX-License-Identifier: Zlib`.
- Third-party headers in `libvnd/` keep the notice of their authors (Arm Ltd, BSD-3-Clause; Eric Blake).
  The list is in `libvnd/THIRD_PARTY.md`. Do not remove those notices when you copy a file.

## Author and contact

Celso de Oliveira, OOPCpure Laboratories. <celso.olvra@oopcpure.com>, <talkwithus@gmail.com>.
