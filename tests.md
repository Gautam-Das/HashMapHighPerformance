
3. Container storage dimensions (chaining)

Different bucket containers stress different semantics.

3.1 Bucket container behavior

Validate with:

std::vector<std::pair<K,V>>

std::list<std::pair<K,V>>

Any container satisfying your ChainingBucket concept

What to test:

emplace_back correctness

erase(iterator) correctness

Iterator validity assumptions

Order stability (or lack thereof)

4. Key dimensions

Keys are the most dangerous input.

4.1 Key types

Trivial keys (int, size_t)

Small objects

Large objects

Non-trivially copyable keys

Move-only keys (if allowed)

4.2 Key equality edge cases

Distinct keys with equal hashes

Equal keys with different lifetimes

Self-assignment (insert(k, v) twice)

4.3 Key lifetime

Temporary keys

Keys destroyed after insert

Keys reused after erase

5. Value dimensions

Values stress storage semantics.

5.1 Value types

Trivial values (int)

Large values (heap-owning)

Non-copyable but movable values

Expensive-to-copy values

5.2 Value overwrite

Insert same key twice

Insert → update → find

Insert → update → rehash → find

6. Hash function dimensions

Hash behavior is critical.

6.1 Hash quality

Perfect hash (no collisions)

All keys hash to same value

Alternating hash values

Random hash distribution

6.2 Hash edge cases

Hash returns 0

Hash returns max(size_t)

Hash depends on object state

Stateful hash functors

7. Capacity and resizing behavior

Resizing is where most containers fail.

7.1 Initial state

Empty table

First insertion

Capacity == 1 (if allowed)

7.2 Load factor thresholds

Insert until just below max_load

Insert exactly at max_load

Insert past max_load

7.3 Rehash behavior

Rehash with no tombstones

Rehash with many tombstones

Rehash after deletes

Multiple rehash cycles

8. Tombstone lifecycle (probing)

This deserves its own category.

8.1 Creation

Delete existing key

Delete same key twice

Delete non-existent key

8.2 Reuse

Insert after delete

Insert multiple times into same tombstone

Tombstone reused before empty slot

8.3 Cleanup

Tombstones cleared after rehash

Load factor includes tombstones

Tombstone count stays consistent

9. Operation interaction sequences

Bugs often only appear across sequences.

9.1 Insert / Find / Remove orderings

Insert → find

Insert → remove → find

Insert → remove → insert

Insert → rehash → find

Insert → remove → rehash → find

9.2 Repeated operations

Repeated insert of same key

Repeated remove of same key

Insert/remove oscillation

10. Boundary and extreme conditions
10.1 Table saturation

Table almost full

Table completely full (probing)

Probe loop reaches capacity bound

10.2 Empty behavior

Find in empty table

Remove in empty table

Rehash empty table

11. Invariant validation (debug-only tests)

These catch silent corruption.

11.1 Slot invariants (probing)

item && isTombstone never true

Empty slots terminate probe

Tombstones do not terminate probe

11.2 Size invariants

size_ matches actual elements

tombstones_ matches tombstone count

size_ + tombstones_ ≤ capacity_

12. Const-correctness & API contracts
12.1 Const access

find on const map

No mutation during find

12.2 Exception safety

Hash throws

Value copy throws

Rehash throws mid-insert

13. Compile-time / type-system tests

Because this is a policy-based template.

13.1 Concept enforcement

Invalid bucket container rejected

Invalid probing strategy rejected

Invalid hash type rejected

13.2 ODR / header safety

Multiple translation units

Inline correctness

14. Performance sanity checks (not benchmarks yet)

Not microbenchmarks — just sanity.

Probing steps stay reasonable

Rehash frequency matches load factor

No accidental quadratic behavior

15. Comparison against reference behavior

Use a known-good container as oracle.

std::unordered_map

Insert same sequence

Compare presence / absence

Compare final size