# LibVnd

Libc-free memory and string primitives (`Mem*`, `Setmem*`, `Str*`) and three small classes
(`Class_DinMem`, `Class_QuickSort`, `Class_BinarySearch`) that follow the OOPCpure standard,
plus `ExecManager.{c,h}`, the execution-control component that is the 2012 ancestor of the runtime's
`ExecManagerClass`.
The runtime in `../runtime` calls `Setmem` from this folder.

- `ExecManager.c` calls `ALLOC_MEMORY` and `FREE_MEMORY`, which the platform supplies. For example,
  `gcc -include stdlib.h -DALLOC_MEMORY=malloc -DFREE_MEMORY=free -I . -I ../runtime -c ExecManager.c`
  compiles without warnings at 32 and 64 bits (GCC 15.2.0, 2026-12-20). The test suite does not use this file.
- Licence: Zlib, see the repository `LICENSE`. Third-party notices: `THIRD_PARTY.md`.
- Test suite: `test/test_libvnd.c`. The build commands and the expected last line
  (`== RESULT: 5529 passed, 0 failed ==`) are in the How-to of the site guide.
