# LStar

An implementation of Angluin's L\* algorithm learns how a target behaves when it has no documentation.

- **The protocol** ([`src/cu/transpiler/lstar/`](src/cu/transpiler/lstar)). It asks the questions that
  teach the engine about a part. Its workbook is
  [`theory/workbooks/Lstar_protocol/`](theory/workbooks/Lstar_protocol).
- **The rulesets.** The protocol writes what it learns to the k-files of
  [base](https://github.com/dstroy0/base/tree/main/includes/file_defs).

## Build

The sources compile with Clang, and the CUDA sources with nvcc.

```sh
git clone --recurse-submodules https://github.com/dstroy0/LStar.git && cd LStar
utils/test/compile_alone.sh         # each C source, with its submodules alone
utils/test/compile_cu_alone.sh      # each CUDA source, with its submodules alone
```

The submodules are MMgr, embedded_types, export, base, tessera, arto, orior and verto.

## Licensing

LStar is free to use under the AGPL, always. The commercial contract and the educator's license each bind the signer to each condition of use. [Licensing](docs/licensing.md) says which one governs a use.

**Author:** dstroy0 (Douglas Quigg) <dquigg123@gmail.com>
