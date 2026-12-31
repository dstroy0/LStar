# LStar

[![build](https://github.com/dstroy0/LStar/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/dstroy0/LStar/actions/workflows/build.yml)
[![suites](https://github.com/dstroy0/LStar/actions/workflows/suites.yml/badge.svg?branch=main)](https://github.com/dstroy0/LStar/actions/workflows/suites.yml)
[![bounds](https://github.com/dstroy0/LStar/actions/workflows/bounds.yml/badge.svg?branch=main)](https://github.com/dstroy0/LStar/actions/workflows/bounds.yml)
[![codeql](https://github.com/dstroy0/LStar/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/dstroy0/LStar/actions/workflows/codeql.yml)
[![sonarcloud](https://github.com/dstroy0/LStar/actions/workflows/sonarcloud.yml/badge.svg?branch=main)](https://github.com/dstroy0/LStar/actions/workflows/sonarcloud.yml)
[![kernels](https://github.com/dstroy0/LStar/actions/workflows/kernels.yml/badge.svg?branch=main)](https://github.com/dstroy0/LStar/actions/workflows/kernels.yml)
[![quality gate](https://sonarcloud.io/api/project_badges/measure?project=dstroy0_LStar&metric=alert_status)](https://sonarcloud.io/project/overview?id=dstroy0_LStar)
[![docs](https://github.com/dstroy0/LStar/actions/workflows/docs.yml/badge.svg?branch=main)](https://github.com/dstroy0/LStar/actions/workflows/docs.yml)

An implementation of Angluin's L\* algorithm learns how a target behaves when it has no documentation.

- **The protocol** ([`src/cu/transpiler/lstar/`](src/cu/transpiler/lstar)). It asks the questions that
  teach the engine about a part. Its workbook is
  [`theory/workbooks/Lstar_protocol/`](theory/workbooks/Lstar_protocol).
- **The rulesets.** The protocol writes what it learns to the k-files of
  [base](https://github.com/dstroy0/base/tree/main/includes/file_defs).
- **Targets.** The lane of a program goes out through its ruleset as SASS, the machine code of NVIDIA GPUs, for each
  architecture. It also goes out as VHDL, which Yosys and GHDL check.
- **A container for vendor code** ([`src/cu/transpiler/vendor_bin_layouts/`](src/cu/transpiler/vendor_bin_layouts)).
  It holds machine code at run time.

## Build

The sources compile with Clang, and the CUDA sources with nvcc.

```sh
git clone --recurse-submodules https://github.com/dstroy0/LStar.git && cd LStar
utils/test/compile_alone.sh         # each C source, with its submodules alone
utils/test/compile_cu_alone.sh      # each CUDA source, with its submodules alone
```

The submodules are MMgr, embedded_types, export, base, tessera, arto, orior and verto.

## The BAR0 driver

The protocol reads the registers of the GPU through a kernel driver:
[`bar0_driver.c`](src/cu/transpiler/vendor_bin_layouts/nvidia/scaffolding/bar0_driver.c) on Windows, and
[`bar0_driver_linux.c`](src/cu/transpiler/vendor_bin_layouts/nvidia/scaffolding/bar0_driver_linux.c) on Linux.

On Windows, the driver carries a test certificate of the machine that builds it. Windows loads such a driver only in the
`testsigning` mode. Turn the mode on in an elevated shell, then reboot:

```
bcdedit /set testsigning on
```

The [README of the driver](src/cu/transpiler/vendor_bin_layouts/nvidia/scaffolding/README.md) has the steps that build,
sign and load it.

Linux has no such mode. A Linux machine with Secure Boot needs a key that you enroll once, and the same README has the
steps.

## Licensing

LStar is free to use under the AGPL, always. The commercial contract and the educator's license each bind the signer to each condition of use. [Licensing](docs/licensing.md) says which one governs a use.

**Author:** dstroy0 (Douglas Quigg) <dquigg123@gmail.com>
