# OOPCpure for Simplicity Studio: SDK extension

The OOPCpure **C code** as Silicon Labs Software Components, so that a project takes it from the *Software Components*
tab: the runtime (`RFC_OOP_C.h`, `ExecManagerClass.{c,h}`) and LibVnd, the libc-free memory and string functions the
runtime calls (`Setmem` and its relatives). This is code for your firmware. The checker that runs inside the IDE is the
Eclipse plug-in of `../eclipse/`.

| Component | Id | Content |
|---|---|---|
| OOPCpure Runtime | `oopcpure_runtime` | `RFC_OOP_C.h`, `ExecManagerClass.h`, `ExecManagerClass.c`; requires `oopcpure_libvnd` |
| OOPCpure LibVnd | `oopcpure_libvnd` | `DataTypeLib.h` and 20 memory and string units |

Extension id `oopcpure`, version 0.1.1, built for the Gecko SDK 4.4.3 (`oopcpure.slce`). The runtime implements
`draft-oopcpure-oop-c-04`.

## Install

1. Download `oopcpure-simplicity-extension.zip` from this folder and unpack it. It holds the folder
   `oopcpure-slc-extension` (with `oopcpure.slce` and `components/`).
2. In Simplicity Studio, add the folder as an extension of your Gecko SDK. Silicon Labs documents this under the
   SDK preferences (*Preferences > Simplicity Studio > SDKs*, select the SDK, *Add Extension...*); the exact menu text
   depends on the Studio version, so follow the SDK extension page of your version if it differs.
3. Open the project's `.slcp`, go to *Software Components*, search for **OOPCpure** and install
   *OOPCpure Runtime* (it brings *OOPCpure LibVnd*).

## Verified

2026-12-21, outside Simplicity Studio: the 21 source files of the two components compile with GCC 15.2.0 (C17) and
link with the `Class_Counter` example of this repository, and the program prints `RESULT: all passed`. The extension
folder was not loaded into Simplicity Studio, which was not available for the test.

## Licence and author

Zlib. Copyright (c) 2026 OOPCpure Laboratories Inc. Author: Celso de Oliveira,
<celso.olvra@oopcpure.com>, <talkwithus@oopcpure.com>. Third-party notices of the LibVnd headers are in
`../../oopcpure/libvnd/THIRD_PARTY.md`.
