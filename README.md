# oopcpurefiles

Reference files of the OOPCpure standard: object-oriented programming for pure C
(ISO C17), for embedded firmware. Maintained by OOPCpure Laboratories.
Licensed under the Zlib license (see `LICENSE`).

Guide, tutorial and map of the concepts: the **Guide** page of the OOPCpure site, `www.oopcpure.com`.

## Layout

| Folder | Content |
|---|---|
| `oopcpure/runtime/` | The runtime: `RFC_OOP_C.h`, `DataTypeLib.h`, `ExecManagerClass.h`, `ExecManagerClass.c` |
| `oopcpure/libvnd/` | LibVnd: libc-free memory and string functions (`Mem*`, `Setmem*`, `Str*`), the classes `Class_DinMem`, `Class_QuickSort`, `Class_BinarySearch`, `ExecManager.{c,h}`, and the test suite in `oopcpure/libvnd/test/` |
| `oopcpure/examples/` | Five conformant classes (`Class_Counter`, `Class_Sensor`, `Class_SensorNameTest`, `Class_TempProbe`, `Class_Ui`) and the driver `test_counter.c` |
| `oopcpure/oopcpure/runtime/` | A second copy of the runtime, identical to `oopcpure/runtime/` |
| `extensions/vscode/` | The VS Code extension: `oopcpure-0.5.25.vsix` and its README |
| `extensions/eclipse/` | The Eclipse CDT plug-in for Eclipse, Simplicity Studio, Code Composer Studio and MCUXpresso IDE: `com.oopcpure.cdt_0.1.1.v20261221.jar` and its README |
| `extensions/simplicity/` | The Simplicity Studio SDK extension (Software Components `oopcpure_runtime` and `oopcpure_libvnd`): `oopcpure-simplicity-extension.zip` and its README |

## The runtime: `oopcpure/runtime/`

Four files make the runtime. Every class in OOPCpure is built from them.

| File | What it provides |
|---|---|
| `RFC_OOP_C.h` | The runtime header: the macros, types and inline functions that the OOPCpure standard defines (`draft-oopcpure-oop-c`). It is included by every class header. `MALLOC_CLASS` and `FREE_CLASS` can be defined before the include to bind the runtime to your allocator, for example `pvPortMalloc` and `vPortFree` under FreeRTOS. |
| `DataTypeLib.h` | The base type and macro library: cross-platform data types, C linkage for cross-compilation, value and pointer cast macros, and bitmask type tokens. It has toolchain branches for MSVC, ARM and other compilers, and it declares `Setmem(dest, length, value)`, the memory-fill primitive that the runtime calls. |
| `ExecManagerClass.h` | The root class. It is embedded as the first field, `base`, of every derived class. It defines `AppStatus` (32-bit control values chosen to resist accidental assignment and bit-flip corruption), the `ExecManagerClass` struct, the allocation flags and the life-cycle API. |
| `ExecManagerClass.c` | The root class implementation: `Create`, `Prepare`, `Run`, `Stop`, `Fail` and `Destroy`, plus `CheckingRunning`. `Create` refuses an instance placed at a misaligned address. |

`ExecManagerClass.c` calls `Setmem`, which is in `oopcpure/libvnd/`.

### Design points the files state

- **Alignment is fixed by the CPU core.** Structures use the natural alignment of the
  target. The headers forbid packing, `aligned()` overrides and field reordering that
  narrows a 4-byte member. They give the reason, measured on 2026-08-10: `integrity` and
  `appStatus` are atomic, a conforming compiler rejects a packed struct that holds them,
  and an unaligned word access faults on ARMv6-M.
- **The root class guards itself.** An `integrity` canary and a corruption-resistant
  `AppStatus` gate every life-cycle call. `integrity` is written before `appStatus`.
- **Include order is safe either way.** `RFC_OOP_C.h` and `ExecManagerClass.h` depend on
  each other, and their include guards make either order work.
- **C17 baseline, C23 where available.**

## The states of a class

`ExecManagerClass` holds the state of every object: `CREATED`, `PREPARED`, `RUNNING`, `STOPPED`,
`FAILED`. `Run` starts only from `PREPARED`, `Stop` only from `RUNNING`; `Prepare` and `Fail` work from
any state.

## Build and run the Counter example

From the root of this repository, with a C17 compiler (run with GCC 15.2.0 on Linux, 2026-12-20):

```sh
gcc -std=c17 -Wall -I oopcpure/runtime -I oopcpure/examples -I oopcpure/libvnd \
    oopcpure/examples/Class_Counter.c oopcpure/examples/test_counter.c \
    oopcpure/runtime/ExecManagerClass.c oopcpure/libvnd/Setmem.c -o counter
./counter
```

The compile prints no warnings, the program exits with status 0 and prints `RESULT: all passed`.

## Run the LibVnd test suite

LibVnd targets 32-bit MCUs, so the test is built at that width (`-m32`; on Ubuntu:
`sudo apt install gcc-multilib`). The exact commands are in the How-to of the Guide page.
The last line is `== RESULT: 5529 passed, 0 failed ==`.

## Licence and notices

- Zlib, see `LICENSE`. Each source file carries `SPDX-License-Identifier: Zlib`.
- Third-party headers in `oopcpure/libvnd/` keep the notice of their authors (Arm Ltd, BSD-3-Clause;
  Eric Blake). The list is in `oopcpure/libvnd/THIRD_PARTY.md`. Do not remove those notices when you
  copy a file.

## Author and contact

Celso de Oliveira, OOPCpure Laboratories. <celso.olvra@oopcpure.com>, <talkwithus@oopcpure.com>.
