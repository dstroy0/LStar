# The ruleset asked of the part

The compiler finds the ruleset of a target. It puts questions to the target and reads what comes back.

- sm_86 is the first subject. It is not the target. nvdisasm and ptxas are the oracle.
- We read no vendor source, and take no shipped ELF apart, to learn a rule.
- **Three searches, each wider than the last.** A listing gives the forms that some compiler happened to write.
  - The widen step turns each of the 128 bits of a form over. It retains every encoding that the disassembler names whole.
  - The sweep cuts the opcode out of a carrier that the part ran, and puts all 4096 values back, from each of 8 carriers. No output of a compiler bounds it.
- **A form is its operation and the type of each operand together.** `SHF.L.U32` with a register in the shift operand, and with a number there, carry one name and are two forms.
  - The assembler puts a number in a different place for each.
  - The old search kept a decode only where it named an operation other than the one it came from.
  - It widened only the 118 forms that a listing gave, never the 433 it found.
- **The type of an operand is a three bit field.** On sm_86, the low word reads as follows:
  - 0x2 for a register in the second and the third operand;
  - 0xa and 0x8 for a constant and a number in the second, and 0x6 and 0x4 for a constant and a number in the third.
  - A register to a number is two bits, through the constant that lies between. One round reaches the constant, and the round after reaches the number.
  - `SHF.L.S32`, `SHF.L.S64`, `SHF.L.U64` and `SHF.L.W.U32` had their number forms only because the carriers of the sweep happened to hold those mode bits. The sweep holds the high word fixed.
- **Measured** (RTX 3070, sm_86, CUDA 13.3): 118 forms listed widen to 2436 over 2 rounds. The sweep adds 373 on top, and the machine file of the part holds 2927 forms.
  - 0 without fields, 0 that differ when read back, and 0 past what it holds.
  - Of about 3200 generated lines across 16 programs, 88 find no form.
- **The walk stops at 2 rounds.** Run to its own end, it does not close: 3128 forms from 118 in 19 minutes, flat at 177 a minute, no plateau.
  - The component that a walk of one bit at a time reaches is the majority of what the part decodes.
  - It would pass the 16384 that a machine holds, and end in `refused` with no report.
  - A form far out carries the operand bits of a chain of forms that it has nothing to do with. That is `PLOP3.LUT` at depth.
- **The 88 that remain are not a search gap.** All 34 forms of the part with a number in the first source operand are single source: BREV, FLO, IABS, I2I, LDC, B2R, BAR.
  - No operation that takes three sources has one there. `SEL Rd, Ra, Rb, P` takes a register at Ra, and no number.
  - These are the `wide_select` and `word_select` of sass.krs, passed a number for `chosen`. The fix is in the ruleset or the generator.
- **Registers.** R0 through R254 hold, and R255 is RZ. The count that the ELF declares gates what holds: R238 and R254 error under a frame that declares fewer.
  - `register_file_holds()` gave 238. The tree no longer has that function.
- **Three comparisons no compiler wrote.** ptxas reads zero and below off the negations of NE and GE.
  - `ISETP.EQ.U32.AND`, `ISETP.EQ.U32.AND.EX` and `ISETP.LT.AND` were in no listing, and nothing ran them before.
  - The widen step reached each one bit out, and each answered right on the part.
- **The rotate the part refuses.** We first asked the funnel idiom that every compiler writes on `SHF.R.U32.HI` and `SHF.L.U32`, with one register passed to both halves.
  - The part answered wrong: `.U32` has no funnel.
  - `SHF.R.U64` and `SHF.L.U64.HI` answer right. Both came out of the widen step. No compiler wrote them.
- **The resident does not ask the ruleset.** ptxas turns the 110 PTX instructions of ptx.krs into 248 SASS that runs.
  - We put a program together by a write into the `cycle_lane` of that cubin, with `cycle_program` as ptxas wrote it. 247 of the 248 survive.
  - `program_unit_written()` answers 0 for SASS, and a resident never asks sass.krs.
  - Its 6 refusals are fail closed and correct: a constant bank past 0, `PLOP3.LUT` operand 6 with no field, and `BAR.SYNC.DEFER_BLOCKING` operand 0 with no field.
  - Also a call to a symbol that its form did not learn.
- **The listing is not the instruction.** Bits 32-39 of `LDG` change nothing that nvdisasm prints. Two instructions that print the same can differ there.
  - 968 of 976 match byte for byte, and all 976 read back right.
- **A loop asked of the part** (Q16, A18). We find `loop_back_if` by questions to the part.
  - Every form in the machine file goes in its place, with its operands filled by their types.
  - The place is at the end of a body that counts N down with `word_add`, and sets the flag with `test_word_nonzero`.
  - On sm_86, 2533 of the 2927 forms assemble, 1715 fall through, and 8 come back on every N, every one a `BRA`.
  - None is cheaper than the next above the spread of its own runs, and `sass.krs` retains its `BRA`.
  - `interface_sass_probe`, given `loop` and a machine file, puts this ask alone against the cubins of an earlier run (`SASS_PATTERN` in `interface_sass_test.sh`).
- **Read back with no disassembler.** `sass_encoding_read` reads an encoding back into its instruction through the forms of the machine file.
  - `sass_loop_walk` checks one emitted instruction as the way back of a loop, on or off, and never changes it (`src/cu/transpiler/vendor_bin_layouts/nvidia/sass_assemble.h`).
  - The walk holds three things. The guard is the flag alone.
  - One label or number operand, added to the address after the instruction, lands on the label.
  - The first operand writes nothing that the loop retains.
  - A caller can stop it at any step. With it off, what the emitter wrote is what runs, as code for constant time needs.
  - It gives the expected step on ten known cases out of ten, and agrees with all 8 forms above.
- **The distance of a branch starts at bit 34**, in four-byte steps. Bits 32 and 33 belong to the operation: `BRA`, `BRA.U` and `BRA.DIV` show the same distance with 0, 1 and 2 there.
  - Of the 2927 forms, 2383 read back as listed. The rest are known limits:
  - two names that the disassembler prints for one encoding (`IMAD.MOV`), and addresses with a uniform register;
  - absolute 64-bit `CALL.ABS` and `JMP` targets, and 380 forms whose operands the assembler cannot place.
- **Not proved.** The suite did not run after the new machine file came in. The run that wrote it passed every check but the comparison against the committed file that it replaces.

## The ask on the host and in the cell

The algebra of each step and the run behind it are P1 to P8 of [query_protocol_table.md](query_protocol_table.md). The code:

- `query_put` and `query_interface_walk` are in `src/cu/transpiler/lstar/protocol/query/`
- `hadamard_order` and `hadamard_links_read` are in `src/cu/transpiler/lstar/protocol/order/`
- `gate_descent.c` is in `utils/test/src/cu/transpiler/lstar/protocol/`
- `interface_sass_probe` is in `src/cu/transpiler/vendor_bin_layouts/nvidia/scaffolding/`

What we know for certain:

- **The ask holds on the host and in the cell** (**proved**, Q1). `query_put`:
  - finds that memory the test owns retains its word (`QUERY_RETAINS`), and leaves it as it was;
  - reads a written word as that word and no other;
  - reads a word that nothing writes as no advance, and reads a bound with no clock as past the bound.
  - `query_interface_walk` retains an ending as the answer of the address that caused it.
- **The gate is a conjunction** (**proved**, Q4). The survivors of the descent equal every candidate asked every case. Both equal what `chain_build` retains with its sweep:
  - add 1,202 of 1,227, take 1,047 of 1,083, up 411 of 698;
  - down 408 of 559, same 0 of 8, 0 lost.
- **The order and its solve** (**proved**, Q5). `4·Sᵀ − 2·J` times `S` is `(n + 1)` times the identity, entry by entry.
  - Every ask covers `(n + 1)/2` links, and any two share `(n + 1)/4`.
  - Integer link costs solve back exactly at 1 to 8 passes.
  - Against one ask a link, the gain is √(n + 1)/2 (**measured** 1.09, 2.07 and 8.16 at 3, 15 and 255 links).
- **Contention** (**measured**, Q7): found on 3.0% with none, 83.6% with up to 80 a pair and 100% with up to 200, over 15 links and 45 sweep asks.
- **One ask, many answers** (**measured**, Q15). One bit a check takes the fewest asks on every relation.
  - Past a share of (3 − √5)/2 that fail, one check at a time costs no more than any scheme that asks a set as one bit.
  - Cited from knowledge: P. Ungar, "The cutoff point for group testing", Comm. Pure Appl. Math. 13 (1960) 49–54.
- **A form asked of the part** (**proved**, Q16). On sm_86, 8 of the 2927 forms in `loop_back_if`'s place answer every count, every one a `BRA`, and `sass_loop_walk` agrees with all 8. The next above the least costs 0.0525 ns a turn more against a spread of 0.9260 (**measured**): no form is cheaper, and `sass.krs` retains its `BRA`.

## An unknown target

- **(d) L from the target.** The engine helps a target find its own ruleset, and the questions of the target are then coherent.
- **(e) Unknown L.** Where we do not know ruleset L, we ask more and more basic questions, fully unbound.
  - We now build a small instance: the emitter holds no constant for the `.version` or `.target` of PTX.
  - It compiles an empty kernel with NVRTC and reads back the header. It gets the part of L that it does not know from the toolchain.
  - Either the registers of a target and their operators, its opcode or assembly, or a partial description of what we think the hardware is.
  - Given a simple set of math, a check of the answers shows at once how the target works.
  - We can ask about illegal operations: what crashes the process. Some systems stop a process that does an operation that their system holds absurd.
  - **Three ways into L, a reading.** The first statement names three ways in: registers with their operators, the opcode list or assembly, or a partial description of the hardware.
    - PTX gives the emitter registers, operators and assembly. The question it still asks is the NVRTC header probe above. Status: not built.
  - **The membership query, a reading.** The second statement is a membership query: a small sum on the own hardware of the target returns its rule. Take q = x / 0 on integers.
    - x86 raises #DE, which Linux gives as SIGFPE, and INT_MIN / −1 raises it too.
    - The SDIV and UDIV of AArch64 return 0.
    - The M extension of RISC-V returns all ones for the quotient and x for the remainder.
    - The div of PTX leaves the value unspecified.
    - One question separates the three rulesets whose manuals define the answer.
    - The manual of PTX leaves it undefined, and the emitter treats undefined as refused.
    - The value that a given GPU returns can equal one of the other three. Thus an observed value cannot pick PTX out.
    - Cited from knowledge, with the sources unread: the Intel SDM, the Arm ARM, the division table of the RISC-V unprivileged specification, and the PTX ISA.
    - The record machine refuses a zero divisor (`cycle_record_internal.h` and `cycle.c`).
    - The own test of the emitter for a zero divisor before each `div.u32` and `div.u64` is not built.
    - Measured (11(f) 3): 7 / 0 faults on x86 and answers 0 on AArch64, the signed division SDIV. We did not measure RISC-V.
  - **Illegal operations, a reading.** The third quote is the negative half of L: the operations that the target refuses, as it kills the process that asks.
    - The record machine holds its own half already, since a refused lane is a question that L does not answer.
    - We must ask the half of the target from a process that can die.
    - A crash is an answer, and the signal or exit status names the broken rule. A tessera job has the same structure.
    - On CUDA, an illegal address leaves the context unusable. Thus the unit of a probe must be a process.
    - SIGILL on an instruction that the part does not have is how an unknown CPU reports its extension sets.
    - Cited from knowledge, with the sources unread.
  - **More basic questions, a reading.** When a question kills the process, the next question must be more basic, from a fresh process.
    - The cell that watches the probes, and the limit on what it knows, are posit 12 ([wants.md](https://github.com/dstroy0/orior/blob/main/theory/workbooks/engine/wants.md)).

## The cell, a probe runner

Each ribosome (posit 12), a small probe program, runs in a child process that the cell can lose.

- The cell records how each one ends (exit status, signal or fault, and output), and sees all inside it. A tessera job has this shape already.
- Status: built (`src/cu/transpiler/lstar/interface/`, `interface_probe_run`, error module 23, `ENGINE_MODULE_INTERFACE`).
- The engine library build does not take it: its test builds it.
- `interface_probe_run` starts a probe in a child process, and records how it ended. A probe is a small program that asks the target one question.
- On Windows, the probe starts suspended in a job object, with the fault dialogs off (`SetErrorMode`, inherited). The job object ends every process in it when the cell lets it go.
- On POSIX, it runs in a process group of its own. A pipe that closes on exec tells a probe that never started from one that exited.
- Its output and errors go to one file that the cell reads back, and its input is empty.
- The cell ends a probe past its limit, with every process that it started.
- The answer is how it ended (exited, signaled, faulted, out of time, not started), and its code.
- Also the rule that a signal or a Windows NTSTATUS names (arithmetic, address, instruction, stack, trap, abort, other), its output and its wall time.
- On Windows, the cell reads an exit status with its top bit set as the fault that ended the process.
- **Measured.** `interface_test.sh` builds the cell and `interface_probe.c`, both in `utils/test/src/cu/transpiler/lstar/interface/`.
  - The probe asks one question a process. It has no optimization, and volatile operands.
  - The test holds each end to the rules of the host: 17 checks, 0 failed on Windows (MSVC, x86-64) and on WSL (gcc, x86_64), each a tessera job.
  - On Windows: 7 / 0 faulted 0xC0000094, INT_MIN / −1 0xC0000095, and a read of address 16 0xC0000005.
  - Also `ud2` 0xC000001D, `__debugbreak` 0x80000003, unbounded recursion 0xC00000FD, and `abort()` 0xC0000409 (the fail-fast of the C runtime).
  - On WSL: both divisions gave SIGFPE, the address and the recursion SIGSEGV, `ud2` SIGILL, `int3` SIGTRAP and `abort()` SIGABRT.
  - SIGKILL ended a probe that hangs at 0.522506 s on Windows and at 0.501591 s on WSL, against a 0.5 s limit.
  - A program that is not there did not start: code 2 on Windows, errno 2 on WSL.
  - On both, exit 0 and exit 3 exit as asked.
  - The output and then the errors come back in one file: 50 bytes on Windows, whose C runtime ends a line with two, and 48 on Linux.
  - A room of 8 keeps 7 bytes and counts the whole output. After each death, a fresh probe exits 0.
  - The test holds each division to the own rule of the part, chosen when it builds (`INTERFACE_TEST_DIVISION_FAULTS`, `INTERFACE_TEST_ZERO_QUOTIENT` and `interface_test_answered`, `interface_test.c`).
  - x86 faults on both, AArch64 answers 0 and INT_MIN, and RISC-V answers −1 and INT_MIN. A part that the test does not know stops its build.
  - 17 checks, 0 failed on three hosts: Windows and WSL as before, and a Raspberry Pi 5.
  - The Pi: Linux aarch64, Cortex-A76, gcc; CPU part 0xd0b, 4 cores and 8 GB, as read from its `/proc/cpuinfo` and `free`.
  - The Pi ran the test as a plain process at nice 10. Tessera did not build there then: its seal and its link needed nvcc.
  - On the Pi, 7 / 0 exited 0 and printed 0, and INT_MIN / −1 exited 0 and printed −2147483648. Neither trapped.
  - The rest matched WSL: SIGSEGV for the address and the recursion, SIGILL for `udf #0`, SIGTRAP for `brk #0` and SIGABRT for `abort()`.
  - The hang ended at 0.500207 s, and the program that is not there did not start, errno 2.
- **One signal for two rules, a reading.** POSIX gives the cell one signal for two rules twice over.
  - SIGFPE is for a zero divisor and for INT_MIN / −1. SIGSEGV is for an address out of range and for a stack past its limit.
  - Windows names each apart (0xC0000094 and 0xC0000095, 0xC0000005 and 0xC00000FD).
  - The cell reports a stack overflow on POSIX as an address fault.
  - To tell the two apart there needs the address of the fault, read on an alternate signal stack (`sigaltstack`, `si_addr`). That is not built.
  - x86 raises #DE for both divisions (cited from knowledge). Windows reports the two as 0xC0000094 and 0xC0000095, and Linux as SIGFPE for both.
  - AArch64 answers both with no trap, 0 and INT_MIN, measured on the Pi. One question, 7 / 0, tells x86 from AArch64.
  - The −1 of RISC-V is in the test from knowledge. We did not measure it.

## Membership queries and illegal operations

A membership query for every instruction that the ruleset uses, with each answer checked against the exact integers of the host.

- Probes of illegal operations: division by zero, INT_MIN / −1, an address out of range, and an instruction that the part does not have.
- These are the readings of (e), run.
- **Built and measured.** `ruleset_reader.h` gives the forms of a ruleset to any code that writes the text of the target.
  - `interface_ptx_probe_main.cu` (`src/cu/transpiler/vendor_bin_layouts/nvidia/scaffolding/`) writes kernels from `ptx.krs` through them. It runs one question a process under the cell.
  - Membership: each of 55 forms answers 65,536 cases against the integers of the host (25 questions).
  - The illegal operations: a load from address 16, a misaligned 32-bit load, trap, and `elect.sync`, which PTX gives to sm_90 and later.
  - `interface_ptx_test` holds each answer, and asks again from a fresh process after every death.
  - **Measured**, a tessera job, both rulesets (the own one of the engine and the flagless one, item 5): 10 checks, 0 failed each.
  - Membership: 25 questions, 0 with a case that differs. `word_div` 62,093 defined cases and `wide_div` 65,345 agree.
  - The rest (a zero divisor) are undefined, and the device answers ffffffff.
  - Illegal address 700, and misaligned 716. The device refused trap with a CUDA error, and the toolchain refused `elect.sync` for this device (sm_86).
  - A fresh probe after each answers 6 + 7 = 0x0000000d.
- **Not proved:** `cell_ptx` gives 2 failed in the matrix run, with no diagnosis (item 13).
- **The wire, a want** (not built; [wants.md](https://github.com/dstroy0/orior/blob/main/theory/workbooks/engine/wants.md) posit 19). The probes of stages 4 and 5 turn on a transport, a bus, a network interface or the frame of a protocol, each found as a `.krs`.
   - To listen is T⁻¹ (E4). The cell knows a peer by the gain I(s : self) = K(s) − K(s | self), a reading.
   - This replaces the byte order and fences of stage 2 as the direction.
   - Boundary, proposed, Doug's to rule on: hardware we own, and wires we have the right to hear.
- **Identity and the forgery guard, wants** (not built; answers to the reading of posit 19, [wants.md](https://github.com/dstroy0/orior/blob/main/theory/workbooks/engine/wants.md)).
   - Identity is proved where a time series is encoded into it.
   - Every cell carries an identity from its spawn: a secret drawn from the noise, with keys from it and its lineage.
   - A hash chain over the series of the cell, with its head signed under the spawn key, proves the holder and order of the series.
   - It does not prove that the series is true, a reading. We do not need the forgery guard yet.
   - The forgery guard is a check that refuses bytes, or a claim of identity, from any source but the named cell. It is a want, with no date.

## More basic constructions

When a question kills its process, or its answer disagrees with the host, that instruction leaves L.

- A construction from more basic operations takes its place, and the cell asks again: a quotient from subtraction and shifts, a product from sums, a carry from a compare.
- This is the "more and more basic, fully unbound" of (e).
- **Built and measured.** A ruleset entry may be a construct, `construct <name> <parameters>` through `end`. Each line is a form of the same ruleset.
  - `{p}` is a parameter, and `{bank:n}` is the n-th scratch register of a bank, fresh for each use.
  - The emitter expands a construct wherever its name is, recursively. Its scratch comes from the own temporaries of the step.
  - `utils/test/src/cu/transpiler/rmc/rulesets/flagless/{ptx,c}.krs` is `ptx.krs` with no condition code.
  - Its 13 carry and borrow forms are constructs on a `%carry` register: the shape of RISC-V, which has no carry flag.
  - **Measured**, each a tessera job under `CYCLE_RECORD_CHECK=1`: the eleven record tests on the own rulesets of the engine, with the caches seeded from those of 2b.
  - As PTX, 11 of 11 at 0 failed, 203 read from the cache and 0 written anew. As C source, 11 of 11, 196 read from the cache and 0 written anew.
  - On the flagless ruleset against a fresh cache: 11 of 11 at 0 failed, 151 programs written as PTX and 5 as C. The interpreter checked every launch.
