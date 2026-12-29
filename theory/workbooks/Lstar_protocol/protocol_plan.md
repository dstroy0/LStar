# The plan of the protocol

**`L*`** is the map from gnascor to a target's definitions, and it is the derived part. The compiler emits whole
files of relations in a shuffled order, and a part then cannot tell measurement from work. It runs them, and keeps
the definition that produced the relation.

    .ksc   the relations put and what came back                       derived
    .kdm   the part keyed to operators: every chain, each costed      derived
    .krs   gnascor to this target                                     written or derived

All three may be partly known. A known entry is information and is never thrown away; derivation fills the rest,
and the agreement of the three is the coherence picture.

**the query protocol** is the form of each ask. The query protocol table holds it, each step of it and its open work: [query_protocol_table.md](query_protocol_table.md).

## File types

    .kcr   Kolmogorov information crystal
    .krs   Kolmogorov information ruleset: one language's forms
    .kcs   Kolmogorov information construction set: what reconstructs information
    .knf   Kolmogorov noise floor
    .kdm   Kolmogorov device map
    .ksc   Kolmogorov system classification
    .klq   Kolmogorov language query
    .klm   Kolmogorov language map
    .kqr   Kolmogorov query record
    .khw   Kolmogorov hardware

Doug names these. Do not add one.

**The name of a file is `<concept or thing>.<filetype>`.** The stem is the concept or thing, and the suffix is its
type. `sass.krs` is how to write SASS and `sm_86.krs` is the ops ruleset for sm_86, grouped with `sm_86.kdm`; `sass.ksc`, `ptx.ksc`
and `avx.ksc` follow the same pattern.

Files with one stem are the set of one member, whatever the stem happens to be. `pair.kdm` and `pair.knf` are a pair's map and that map's floor. `set.kcr`, `set.kcs` and
`set.knf` are one set's crystal, the set that reconstructs it, and its floor. Nothing outside the filename
binds them. No member has to carry each face: a member holds as many as it has answers for.

**`Lstar.klq` is the bridge between languages.** Its stem is `L*`, the map from gnascor to each target. It holds
the questions put across languages, and what came back. That is each pair of forms whose sameness the text leaves
open, and the cases asked. It also holds the verdict: closed as two operations with the witness case, or open with
its count of cases alike.

The form names of the schema are its keys, and they belong to gnascor and to no target. A language attaches to it by
its `.klm`, as `cu.klm` and `sass.klm` do. That is the forms of the language, keyed to the operations that it
answered for, grouped by stem with its other files. A map from one language to another goes through the bridge,
`cu.klm` to `Lstar.klq` to `sass.klm`. A language that nobody met before attaches the same way.

A floor is conceptual and not a fixed quantity. That leaves its definition open to `L*`, and lets each member
carry the floor that its own set needs. Thus the floors of two members are not comparable by default. That is
correct for the fingerprint of one member. Check it before you quote a number across two.

What follows from that is a rule about membership. From the own floor of one member, agreement is not even
symmetric. A member with a fine floor reads a neighbor as different, while the neighbor reads it as the same. At
the coarser of the two floors it is symmetric, and still not transitive. `utils/maint/engine/order_check.py` shows
three members where the first agrees with the second, the second with the third, and the first with neither.

Thus pairwise agreement names no set. The question of which members share a stem has no answer apart from the
order of the asks. A group needs one of two things in writing. One is a representative for each member to meet. The
other is a rule that builds the group and names its anchor member. The rule exists, with its anchor as the
representative (Open 5 of the query protocol table).

**`.kdm` grows to whatever specificity a part needs.** It holds as many answers as it has: a general answer
block, and under it a map that is optimal on one device alone. A driver written by hand is general worst
case, because a person writes it once and cannot write one per device. Nobody writes these. Thus a specific map costs
nothing to keep, and the general block stays as the fallback for a part
with no map yet.

## The method

**All learning goes through the query protocol, and through nothing else.** An ask is
`[ADDRESS] -> (QUALIFIER) -> [COST] -> BIT`, put with `host_put` and read with `host_read`
(`src/cu/transpiler/lstar/protocol/query/host_entry.h`), with nothing between them and the part. No outside tool is in the loop: no
compiler, assembler, disassembler, object reader, vendor runtime or driver library. A word that went through one is
that tool's answer and not the part's.

The SASS probe under `utils/test/src/cu/transpiler/lstar/interface/` and everything it calls
(`nvcc`, `nvdisasm`, `cuobjdump`, `interface_ptx_probe`, the vendor runtime) is scaffolding. It is an answer key in the
sense of `precepts.h`. A reader may use it to form a question, and to check a derivation after the run. It is never a
channel of a derivation, never the place where the work resumes, and never a source of protocol answers.

When the way to reach a part is unclear, the answer is the protocol at the addresses of the part. It is never a tool
that already knows.

Ask, and remember the answer. It does not get more complicated than that at any layer. The baseline is asks in
memory. A chain profile is asks in memory at each cut. The best path is a comparison of two sets of asks in memory.
There is no model and no prediction, and a known entry never goes away.

**Gate, then rank. Never one score.** A relation holds or it does not, and that answer carries no noise. A
cost is a measurement, and each cost carries noise. The two do different jobs, and nothing ever adds them together.
Precepts filter the candidates down to the admissible ones, and cost orders the survivors.

Put both in one number, and a cheap wrong arrangement outranks a correct slow one. Nothing in the result then
tells which type of agreement won. Kept apart, measurement noise can cost speed and can never cost correctness. The
gate removes each wrong arrangement before the rank starts.

The count of arrangements that survive the gate is itself a reading, and it stays. One survivor means the precepts decide
that operator. Many means they do not, and the answer to that is another relation, never more measurement.

**A precept is a question to put, never an answer to write.** Ask a target whether `1,1 -> 2` holds in its
definition, and the loop works. Read what the answer should be and write it into the `.krs`, and the loop lies to
itself. Both look like a use of the precepts.

`precepts.h` and `word_web.h` are answer keys. A reader may use them to
form a question, and to check a derivation after the run. Nothing that derives may read them to fill a form in.

A count of precepts satisfied is not a score either, and the reason is separate from the one above. Put five cases
to the candidate set of the ladder, and one of them decides it alone. The other four are surplus, and the rest then
imply each of the five. A count over a set like that weights one fact several times, at weights that nobody set.

Cut the set down to its subset that decides before you take any count off it.
`utils/maint/engine/order_check.py` does that mechanically. Run it each time you add a case.

**An answer holds only under the conditions of its ask.** A reading is an answer for the part and the size of
its ask, and for nothing else by default. A foundation that carried three stories is no foundation for a tower. It is
not a floor of some other structure either.

`order_check.py` prices both transplants. The best arrangement at one size costs 79 times the best at a larger one.
A winner spliced onto another part costs 3 times the own best of that part. Across both at once, the penalties
multiply. Some parts agree and some do not, and no reading from one part says which.

So each answer carries the part and the size beside it. A reader outside either has nothing, and has to ask. The
general block in `.kdm` is the fallback for a member with no measurement. It is never a result borrowed from a
member that has one.

## How a program goes through its rulesets

**The transpiler never becomes a compiler.** It reads a program through one ruleset and writes it through another,
form for form, by the place of each form in the schema. It gets nothing that the back end of a compiler does. It has no
pattern read off source text, no type promotion, no fold by heuristic and no instruction chosen by hand. It has no
pass that rewrites what a form wrote.

What the transpiler does not know, it asks of the part through
the query protocol. The answer goes into the files, and never into the transpiler as a pass.

**Files separate concerns instead of data.** Each file holds one concern, and its stem names the concept or thing:
- `<target>.krs` is how to write the target.
- `<part>.krs` is the operations of the part: its base operations, its chains through the limbs of a register, and
  each operation of its own.
- `<part>.kdm` is the device map: the registers, widths, loads, stores and pipes of the part.
- `<target>.ksc` is what the system said: its classes and its folds.

No file defines an operation twice, and no form name defines an operation again for a width or a sign.

**An entry names its relation on its own line.** A reader reads a file as a dictionary of entries. No entry waits on
another, and no file needs a read before another. The place of a line in its file does not decide what it means.

**The search for absurdities goes in layers, and the layers are a web.** First read each file alone, and find its
absurdities there. Then read the relations between the files that a target reads together. Then read the whole set
against the schema. Then read the map from the set of one target to the set of another. Each layer builds on the one
before.

The first look at a set is an experiment: load the files in Python and check them against each other until the
absurdities show. What the experiments find then goes into the own logic of the reader (`ruleset_core_relation.h`).
It reads any combination of files, knows no target, and holds no container of the standard library. Its memory
belongs to the caller, sized from the files.

**A relation has a witness or is open.** A relation has a witness where each set with its entries holds it. It is
then a verdict on any part of a set that a reader reads. A relation of absence holds only of a whole set, and we
know of no whole set. Thus it is open, and never a verdict.

**The query protocol learns the absurdities.** The text witnesses that two names are one operation, and only the
part witnesses that they are two. The protocol puts to the part what the text leaves open, as it puts the forms of
a position, in the order of the descent. The first case apart closes a pair as two operations. A pair alike on each
case asked stays open with its count of cases (Q19, P10 in the query protocol table). Its questions and answers go
to `Lstar.klq`, and the operations of each language read off them to the `.klm` of that language.

A finding goes into the query protocol or into the files. It never goes into the engine's tooling under `utils/maint` or `utils/test`, which reads the engine and is
not where the engine learns.

## Open

1. **`.krs` has no derived half.** Five exist, all by hand. No ask can complete one. A partly written one is the
   normal case and not a failure.

2. **The answer keys still hold the weight.** `precepts.h` holds 19 precepts and `word_web.h` 19 words, both typed.
   `sm_86.khw` is one run's output read back as an input. These are for checking a derivation against. Nothing
   that derives may read them.

3. **Not every relation has an ask.** An atomic add has no relation put for it. `global_add_atomic_word` waits on
   that, and not on a name a disassembler will not print.

4. **VHDL is a target on the Pi**, built on the `cell_tracking` branch at `bbc464b`, off main. State forms cut the
   program into clock states and `vhdl.krs` writes a clocked entity. In progress, uncommitted, and the device
   writes where the host refuses.
