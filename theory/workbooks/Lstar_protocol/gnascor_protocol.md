# The protocol in gnascor

## File types

The eight k-file types and the two compiler faces. Doug names these; do not add one.

**Coherence.**

| suffix | name | holds |
|---|---|---|
| `.ksc` | Kolmogorov system classification | what the system said: its classes and its folds |
| `.krs` | Kolmogorov information ruleset | the coherence rules |
| `.klq` | Kolmogorov language query | the questions put across languages and what came back |
| `.klm` | Kolmogorov language map | a language's forms keyed to the operations it answered for |
| `.kqr` | Kolmogorov query record | every ask put to a member and what came back, then the paths read off them |
| `.khw` | Kolmogorov hardware | the part's instructions as the part answered them: each form, its encoding and its operands' fields |

**Data.**

| suffix | name | holds |
|---|---|---|
| `.kcr` | Kolmogorov information crystal | information at or near its Kolmogorov complexity |
| `.knf` | Kolmogorov noise floor | a measured noise floor |
| `.kcs` | Kolmogorov information construction set | what reconstructs information |

**Host ruleset.**

| suffix | name | holds |
|---|---|---|
| `.kdm` | Kolmogorov device map | the hardware map |

**The name of a file is `<concept or thing>.<filetype>`.** The stem is the concept or thing, and the suffix is its type. `sass.krs` is how to write SASS and `sm_86.krs` is the ops ruleset for sm_86, grouped with `sm_86.kdm`; `sass.ksc`, `ptx.ksc` and `avx.ksc` follow the same pattern.

Files with one stem are the set of one member, whatever the stem happens to be. `pair.kdm` and `pair.knf` are a pair's map and that map's floor. `set.kcr`, `set.kcs` and `set.knf` are one set's crystal, the set that reconstructs it, and its floor. Nothing outside the filename binds them. No member has to carry each face: a member holds as many as it has answers for.

A floor is conceptual and not a fixed quantity. That leaves its definition open to `L*`, and lets each member carry the floor that its own set needs. Thus the floors of two members are not comparable by default. That is correct for the fingerprint of one member. Check it before you quote a number across two.

**`.kdm` grows to whatever specificity a part needs.** It holds as many answers as it has: a general answer block, and under it a map that is optimal on one device alone. A driver written by hand is general worst case, because a person writes it once and cannot write one per device. Nobody writes these. Thus a specific map costs nothing to keep, and the general block stays as the fallback for a part with no map yet.

**`.kqr` is the query record.** It holds the asks put to a member, and the paths read off them. That is each probe and what came back, with costs, refusals and censored samples each marked. Then the best path per problem over those same asks. It takes the stem of the rest of the set. That face, `.kdm` and `.knf` under one stem are the coherence map of a member, and fingerprint it exactly.

It carries the general and specific split of `.kdm`. A generic block is good for any member of a class. A specific block holds the best combination available for one section of one member. With the asks beside the paths, the fingerprint is independent of `.kdm`, and not a cache of it. A refused or censored probe appears nowhere in a table of chain costs, and it separates two parts that cost the same.

## The ask

The basic part of any system is an address of some type. Ask a question at the address to qualify it, and the operations that are legal assign coherence through a cost. A protocol with its root in addresses, qualifications and operational costs is a physics engine for semantics. Each system in existence recognizes an address space. Each system experiences friction in time, compute and latency. With that friction as the metric for coherence, the protocol evaluates truth by systemic alignment and efficiency, in place of rigid rules.

    [ address ] -> ( qualifier ) -> [ measured cost ] -> binary result (1 or 0)

### Protocol components

- **The address (`@`).** The destination system, node or property. It is agnostic: a memory address, a URI, an API endpoint, an LLM context key, or a key of `Lstar.klq` read through a language's `.klm`.
- **The qualifier (`?`).** The binary question asked at that address, phrased to demand a state validation and never a data payload.
- **The cost bound (`$`).** The max metric the host may spend to fetch the answer, in cycle times, latency, tokens or energy. An answer inside the threshold proves structural coherence. An answer past it drops into incoherence. A derivation gives the bound, and never an author; see below.

### The unbound pass

An ask with no bound returns the measured cost in place of a bit. That is a measurement, never a verdict, and it gives the bound its figure.

The spread of unbound costs across many asks is the baseline, written to `.knf`. Each bound after that is relative to the baseline. No absolute figure enters the language. Write `$10ms` into a query by hand, and you write a scale into the machine. At each other point, the machine has no optimization for any scale.

The unbound pass also says where to go. Expand a cheap address. Chain or prune an expensive one. A dendritic search with no such signal expands everywhere at once.

### Slicing a chain

A chain carries one cost, and one number names no part of it. The unbound ask goes over sets that cover the links of the chain, in a known order. Each ask covers half the links, and any two overlap on a quarter. The cost of each link comes out of all the answers together, in exact integers.

A chain read this way gives a profile where a total was, and the expensive link gets a name instead of an inference. The difference between two adjacent cuts does not do this. It lands the noise of two measurements on one link, and one link sits under the floor.

Cross-branch comparison follows from the slices. Each arrangement that produces an operator is a branch. Each branch slices into the same relation. A comparison of them link by link gives the best path for a given problem.

The comparison is the signed difference at each link, and never the totals. A total does not change when the two branches trade places, and which branch holds a link does. A total is blind to the question.

The sign at a link is lead or rite, inside the floor is dual, and pass marks where the sign changes. A branch that reads worse as a total can hold the cheapest link for the job. Only a sliced reading sees it.

### The gate

Before it reads any cost, the gate decides which arrangements hold the relation at all. It is orior's own descent. Each candidate arrangement is an alignment, and the cases of the relation are the needle. The descent places the case that prunes the most, and stops where the best case prunes nothing. The survivors are its answer.

The host plans it against arithmetic that each system that computes agrees about. The target gets only the cases that it placed. A plan that steers badly costs speed and never a wrong survivor, because survival is a conjunction.

### The bridge

An ask between languages goes to a key of `Lstar.klq`, through the `.klm` of a language. The key is a schema form name, and belongs to no target. The qualifier is a relation of the entries that the key names, and the relation has a witness or is open.

The text witnesses that two names are one operation, and only the part witnesses that they are two. Put two forms on the cases of the key. The first case apart closes them as two operations. Alike on each case asked, they stay open with their count of cases.

We know of no whole set of entries, and a reading of a part of one takes three values. A relation with a witness that holds reads 1 in each set with the part. A given name reads 0 against its absence in each such set. The rest is gray, no answer. A map from one language to another goes through the bridge, `cu.klm` to `Lstar.klq` to `sass.klm`. Each language maps once, to the bridge, and never to each other language.

The own table of the query protocol holds each step above, its status and the run behind it: [query_protocol_table.md](https://github.com/dstroy0/LStar/blob/main/theory/workbooks/Lstar_protocol/query_protocol_table.md).

The method does not get more complicated than this at any layer. Ask, and remember the answer. The baseline is asks in memory. The profile is asks in memory at each cut. The best path is the comparison of two sets of asks in memory. There is no model and no prediction.

Two readings that it has to keep straight.

- **A watchdog stop is not a cost.** An unbound ask still needs a wall or the loop hangs. But a hit on the wall is a censored sample, and not a measurement. A baseline built with no mark on them reads low.
- **A baseline goes stale.** The host under load now is not the host idle later. The reference ask goes beside the real one, with a measurement in the same conditions. It replaces a figure taken once and carried forward.

### The coherence metric

The protocol forces non-binary, messy system realities into a strict 1 or 0. It measures the relationship between the target state and the resource cost.

- **Input state 1, coherent or resonant.** The address exists, the qualifier is true, and the answer came back inside the legal cost budget.
- **Input state 0, incoherent or dissonant.** The address is not there, the qualifier is false, or the operation was too expensive. It timed out, threw an error, or took too many cycles.

- **No input state, gray.** A relation open on the part of a set read, as at a key of the bridge with no verdict, is no answer. It is not 0: void is an answer of no.

Slowness and friction equal an automatic 0. Incoherence is a systemic failure to align.

### Syntax architecture

```
// Step 1: query two independent external addresses
left_input  = @system.auth?is_active($5ms)
right_input = @db.user_session?is_valid($12ms)

// Step 2: the branch engine evaluates the pair
branch_result = [left_input, right_input]

// Step 3: resolution to mnemonic
output -> evaluate(branch_result)
```

### Direct protocol execution

| scenario | left address | right address | cost matrix | pair | mnemonic | meaning |
|---|---|---|---|---|---|---|
| Optimal path | Valid (1) | Valid (1) | both under budget | 1, 1 | dual | Total alignment; proceed at max priority. |
| Degraded path | Valid (1) | Valid (1) | right branch took too long | 1, 0 | lead | Left system is stable and right system is dragging; fall back to left context. |
| System failure | Timeout (0) | Error (0) | out of bounds | 0, 0 | void | The operation collapsed into noise; halt and reset state. |
