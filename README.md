# oopcpurefiles

Reference files of the OOPCpure standard: object-oriented programming for pure C
(ISO C17), for embedded firmware. Maintained by OOPCpure Laboratories.
Licensed under the Zlib license (see `LICENSE`).

## The runtime — `oopcpure/runtime/`

Four files make the runtime. Every class in OOPCpure is built from them.

| File | What it provides |
|---|---|
| `RFC_OOP_C.h` | The runtime header: the macros, types and inline functions that the OOPCpure standard defines (`draft-oopcpure-oop-c`). It is included by every class header. `MALLOC_CLASS` and `FREE_CLASS` can be defined before the include to bind the runtime to your allocator, for example `pvPortMalloc` and `vPortFree` under FreeRTOS. |
| `DataTypeLib.h` | The base type and macro library: cross-platform data types, C linkage for cross-compilation, value and pointer cast macros, and bitmask type tokens. It has toolchain branches for MSVC, ARM and other compilers, and it declares `Setmem(dest, length, value)`, the memory-fill primitive that the runtime calls. |
| `ExecManagerClass.h` | The root class. It is embedded as the first field, `base`, of every derived class. It defines `AppStatus` (32-bit control values chosen to resist accidental assignment and bit-flip corruption), the `ExecManagerClass` struct, the allocation flags and the life-cycle API. |
| `ExecManagerClass.c` | The root class implementation: `Create`, `Prepare`, `Run`, `Stop`, `Fail` and `Destroy`, plus `CheckingRunning`. `Create` refuses an instance placed at a misaligned address. |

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

## Compile check

The runtime source compiles on its own with a C17 compiler:

```sh
cc -std=c17 -Wall -Wextra -c -Ioopcpure/runtime oopcpure/runtime/ExecManagerClass.c
```

## Contact

talkwithus@oopcpure.com
