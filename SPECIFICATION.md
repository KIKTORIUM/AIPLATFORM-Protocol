# AIV1 registry replay on Bitcoin regtest

**AIPLATFORM PROTOCOL · KIKTOR CORE · EXP-3 Candidate 2 · RC3.1**

**Developer Preview 1 · historical replay only.** This profile is confined to the Bitcoin regtest deployment below. See [LICENSE](LICENSE) for redistribution terms. No sales or mainnet activation.

## 1. Scope and outcomes

This document defines how to derive the registry at a specific block from one complete, validated Bitcoin history. A conforming implementation given the same deployment, history and query MUST derive the same registry state, event decisions, counters and lookup result. MUST denotes a requirement. MAY denotes an implementation choice that preserves those results.

The only namespace is the ASCII text `ai`. It has no owner or privileged registrar. An application owner is a 44-byte Ed25519 SubjectPublicKeyInfo (SPKI). Registry entries convey no DNS rights, login permission, Bitcoin spending authority or proof of possession. The Bitcoin fee payer, release signer and transaction relay have no authority over registry transitions.

Readers MUST distinguish three kinds of processing outcomes.

| Condition | Result |
| --- | --- |
| Block, pin, source, resource or backend failure | Abort the read with `UNKNOWN`. Withhold every partial ownership claim for that read. |
| Valid Bitcoin transaction fails carrier selection | Ignore the transaction. Leave registry tables, event counters and trace unchanged. |
| Selected event | Produce exactly one application decision. Count `ACCEPT` as accepted and every other decision as refused. Continue after a refusal. |

A refusal MUST leave the three registry tables unchanged. It still contributes to the trace and counters. Unexpected implementation exceptions MUST abort the read.

## 2. Deployment and trust inputs

The reader MUST obtain the deployment descriptor independently of the input blocks. These constants define the RC3.1 deployment.

| Field | Value |
| --- | --- |
| Network | Bitcoin regtest |
| Bitcoin genesis ID, display hex | `0f9188f13cb7b2c71f2a335e3a4fc328bf5beb436012afca590b1a11466e2206` |
| Anchor height | 120 |
| Anchor block ID, display hex | `3c3a8decd04944f210121148dbdb2645cf40559f29894ba86ef58e8d88645376` |
| First active height | 121 |
| Carrier marker | ASCII `AIV1`, hex `41495631` |
| Derived registry genesis G, hex | `445713dd3918d357b6694c00cdde2476f274fa09a66f555b1224003e12dd4fd9` |

The target is a height and complete display hash. A historical reader MUST have a separately established target pair and full blocks 1 through the target. An active-chain reader MUST pin the selected tip before reading and verify that it and the relevant ancestry still match before returning a result. The caller supplies a validating Bitcoin Core chain or an authenticated historical capture. Chain selection, consensus, scripts, unspent outputs and difficulty rules remain the provider's responsibility. Application replay MUST NOT select a winner by comparing archive lengths, mempool arrivals, fees, timestamps or service responses.

Abort if the target precedes activation, any required block is missing, the anchor differs, the requested target differs, or a live source changes its pinned tip during the read. An anchor obtained by looking up height 120 in the candidate archive cannot supply independent trust. A different anchor defines a different deployment. No table, pending entry, signature context or cache may be imported from another deployment or marker.

## 3. Binary conventions

`||` means byte concatenation. `H(b)` means one SHA-256 of bytes. `HH(b) = H(H(b))`. Application digests are 32-byte strings in digest order. Bitcoin block hashes and transaction IDs use **display bytes** wherever they appear in the deployment, output or trace. Obtain display bytes by reversing the 32-byte internal `HH` digest. Hex-decode an already displayed hash directly. Merkle calculations and header fields retain internal byte order.

`E(x)` means definite-length canonical CBOR with the following restricted encoding.

* Major type 0 represents unsigned integers through `2^53 − 1` inclusive. Heights and height-derived deadlines MUST fit `0..4294967295`. Check before arithmetic can wrap or lose precision.
* Major types 2 and 3 represent byte strings and ASCII text. The length counts bytes. Quoted literals in the formulas denote case-sensitive text. Hashes, signatures, SPKIs, commitments and registration secrets denote byte strings unless expressly rendered as hex text.
* Major type 4 represents an array. Encode its count followed by each element in order. Genesis uses exactly the byte `f4` for false.
* For unsigned argument or length `n < 24`, emit one byte `32 × major + n`. Otherwise use `32 × major + a` with `a` equal to 24, 25, 26 or 27 followed respectively by 1, 2, 4 or 8 bytes of unsigned big-endian `n`. Use the shortest width that fits.

In every CBOR array, encode the bare label `name` and the action tag as text (major type 3). For example, the name in `polaris.ai` encodes as `67706f6c61726973`. The compact wire body uses just the bare ASCII bytes. The state header uses text for the lowercase hexadecimal namespace ID.

No maps, tags, alternate encodings, additional fields, trailing bytes or indefinite lengths are allowed. A reader accepting any intermediate encoded envelope MUST verify exact byte equality after canonical re-encoding. Definitions below place arrays inside arrays as values. Only an explicit call to `E` serializes a value.

## 4. Domain and identifiers

Let `btc0` and `anchor` be the 32 display bytes of the two fixed Bitcoin IDs in section 2. Derive the following values exactly, retaining the EXP-1 identifier domain and both Candidate 1 strings.

```text
D(x)          = H(E(x))
M(tag, p)     = E(["AIPLATFORM", "EXP-3", tag, p])
F(tag, p)     = H(M(tag, p))
I(tag, p)     = D(["AIPLATFORM", "EXP-1", tag, p])

timed         = "AIP-SIGNED-COMMITMENT-EXP-3-CANDIDATE-1"
profile       = "AIP-OPEN-REGISTRY-EXP-3-CANDIDATE-2"
policy        = "IMMUTABLE-OPEN"
salt          = D(["KIKTOR-LAB", "REGTEST-AIV1-1", btc0, 120, anchor, 121])
base          = F("GENESIS", [3, "AIP-REGISTRY-EXP-3", "AIP-ED25519-STRICT-1",
                  "AIP-REGISTRATION-COMMITMENT-EXP-3", "btc-regtest", salt,
                  "ai", policy, 6, 144, 100000, 100000, false])
life          = F("LIFECYCLE-GENESIS", [base, timed,
                  "AIP-REGISTRATION-LIFECYCLE-CANDIDATE-1", 12, 6, 144, 4294967295])
G             = F("OPEN-REGISTRY-RULES",
                  [life, profile, "CONSUMED-COMMITMENT-GUARD-1"])
zoneId        = I("NAMESPACE", [G, "ai"])
id(name)      = I("NAME", [G, "ai", name])
instance(name)= I("INSTANCE", [id(name), 0])
```

Verify the derived `G` against section 2. Generation is always zero, including after transfers. Revision and generation are separate. All signatures, commitments and identifiers MUST use this deployment's `G`.

## 5. Block stream

Initialize the previous display ID to `btc0`. Process full raw blocks in consecutive height order, including blocks with no selected operations. Validate each block before applying its events.

1. Read exactly 80 bytes of header. Compute its display ID as `reverse(HH(header))`. Its parent field at bytes 4–35 MUST equal the previous internal digest. Verify the requested ID wherever supplied, the height-120 pin and the final target. The closed capture uses fixed regtest bits `0x207fffff`, encoded as `ffff7f20`. The supplied reader also checks the displayed hash as an unsigned big-endian integer against `0x7fffff × 256^29`.
2. Decode the transaction count and transactions in order, consuming the block exactly. All Bitcoin CompactSize values MUST be minimal. A byte through 252 encodes itself. Prefixes `fd`, `fe` and `ff` carry unsigned little-endian integers of 2, 4 and 8 bytes, respectively, with minima 253, 65536 and 4294967296. Bound every length and count by the remaining input before allocating or reading. Require at least one transaction.
3. Decode the four-byte version, optional witness marker and flag `00 01`, input count and inputs, output count and outputs, optional witness stacks, and four-byte locktime. Each input has a 36-byte outpoint, CompactSize-prefixed script and four-byte sequence. Each output has an eight-byte little-endian amount and CompactSize-prefixed script. A witness stack per input consists of a CompactSize item count and that many CompactSize-prefixed byte strings. Reject unknown witness flags and witness serialization with all stacks empty.
4. Require nonempty inputs and outputs. Transaction 0 MUST be the sole coinbase, with exactly one null outpoint (32 zero bytes and index `ffffffff`) and a 2–100 byte script. Reject null outpoints elsewhere and repeated outpoints within a transaction. Each amount and the transaction output sum MUST be in `0..2100000000000000` satoshis. Block weight `3 × strippedSize + totalSize` MUST be at most 4000000. Both block sizes include the header and transaction count. Stripped serialization removes marker, flag and witness stacks.
5. Compute the txid Merkle root from `HH(strippedTransaction)` in serialized order. Compare the internal root to header bytes 36–67. At each level reject equal actual siblings before duplicating the final child of an odd level. Hash each pair with `HH(left || right)`. A single leaf is its own root.
6. For witness commitment verification use the highest-index coinbase output with script length at least 38 and prefix `6a24aa21a9ed`. When present, require the coinbase witness to contain exactly one 32-byte reserved value. Form the witness tree with a 32-zero-byte coinbase leaf and `HH(fullTransaction)` for all others. Verify the 32 bytes after the prefix equal `HH(witnessRoot || reservedValue)`. Any witness serialization without a commitment aborts the read.

All transaction and output indexes are zero-based and retain their original positions. Never renumber filtered transactions.

## 6. Carrier selection

Skip the coinbase. For each other transaction count **all** output scripts beginning with byte `6a`, regardless of amount, push validity or marker. Exactly one such output MUST exist, and its amount MUST be zero. The complete script MUST be `6a || pushLength || data`, with the following minimal encoding for `n = length(data)`.

| n in bytes | pushLength |
| --- | --- |
| 6–75 | One byte containing n |
| 76–255 | Byte `4c` then one byte containing n |
| 256–1029 | Byte `4d` then n as a two-byte unsigned little-endian integer |

Require `data = ASCII("AIV1") || type || body`, with a single byte type equal to 1, 2 or 3 and a body of 1–1024 bytes. Ignore the transaction on any selection failure, including other markers, unknown types, multiple data outputs or additional script bytes. Do not try another decoding context. A selected packet with invalid compact fields is handled as an application event.

## 7. Compact packet and authorization

At heights below 121 every selected event returns `INACTIVE` before decoding. At active heights use the first failing step below. All packet integers are unsigned **big-endian**. Widths in the table are in bytes. The body contains no length prefixes.

| Type | Fields in exact order | Body length |
| --- | --- | --- |
| 1, commit | actor 32, C 32, validFrom 4, signature 64 | 132 |
| 2, reveal | actor 32, name L, secret 32, signature 64 | 128 + L |
| 3, transfer | actor 32, name L, revision 8, recipient 32, signature 64 | 136 + L |

**Step 1. Decode or return `WIRE`.** For a commit require exactly 132 body bytes. Only for a reveal or transfer, subtract the fixed width (128 or 136) to obtain L and read L bytes beginning at body offset 32. A name consists of 1–63 lowercase ASCII letters, digits or hyphens, with alphanumeric first and last bytes. Validate raw bytes. No high-bit masking, dot, namespace suffix, case folding or normalization is allowed. Reject invalid lengths, noncanonical labels and revisions above `2^53 − 1`. At an active height, a malformed length, label or oversized revision takes precedence over a key error. Unknown marker or type was already excluded at selection.

Prepend the 12 bytes `302a300506032b6570032100` to each raw key to reconstruct a full 44-byte SPKI. Use the full SPKIs in all arrays, tables, comparisons and hashes. Reconstruct the following payload `p` and action tag.

| Type | Payload p | Tag |
| --- | --- | --- |
| 1 | `[timed, G, actor, C, validFrom]` | `TIMED-REGISTRATION-COMMIT` |
| 2 | `[3, G, 2, actor, "ai", name, secret]` | `REGISTRATION-REVEAL` |
| 3 | `[3, G, 3, actor, "ai", name, instance(name), revision, recipient]` | `OWNERSHIP-TRANSFER` |

The envelope is `E([p, signature])`. A sender using compact encoding MUST recover the same type and byte-identical envelope when decoding. For reveals compute `C = F("REGISTRATION-COMMITMENT", [G, "ai", name, actor, secret])`. The commitment binds the actor, deployment and label. The reveal provides the 32-byte secret. Replay does not require any wallet backup or unpublished data.

**Step 2. Check context and timing.** The reconstructed fields fix the timed profile, version, operation number, genesis, namespace and instance. A generic envelope validator checks `TYPE` before `GENESIS` and validates labels before keys. An AIV1 reader generates these fixed fields internally. Invalid compact labels have already returned `WIRE`. A signature made for a different deployment must be verified under the fixed context only.

For a commit return `OVERFLOW` if `validFrom + 12` or `h + 144` exceeds 4294967295. Next return `EARLY` for `h < validFrom`, then `LATE` for `h > validFrom + 12`. Both window endpoints are inclusive.

**Step 3. Check keys or return `KEY`.** Require canonical Ed25519 SPKI and a strict point for the actor and, on transfer, the recipient. A strict point uses a canonical 32-byte encoding of a point on the curve, in the prime-order subgroup, excluding identity. Require the C2 libsodium predicate `crypto_core_ed25519_is_valid_point` to succeed on each such encoding. An unavailable backend aborts replay.

**Step 4. Verify or return `SIGNATURE`.** Split the 64 bytes as `R || S`. Require the same strict point check on R. Interpret S as a 32-byte unsigned **little-endian** integer strictly below `2^252 + 27742317777372353535851937790883648493`. Verify pure Ed25519 with the actor's 32-byte public key on exactly `M(tag, p)`. No prehash, extra tag, marker, outer envelope or fallback signature domain is permitted.

## 8. Ordered registry transitions

Initialize empty `names`, `pending` and `consumed` tables at height zero. The name key is the bare ASCII name. The commitment key is the ordered pair `(actor, C)`. Advance height once for every validated block. Before its first event, delete pending rows with `expiresAt < h` and consumed markers with `until < h`. Equality retains the row. Process selected events in transaction order.

After authorization, apply the following procedure atomically. Each return other than `ACCEPT` exits before any mutation.

```text
commit:
    k = (actor, C)
    if k in consumed                             return CONSUMED
    if k in pending                              return DUPLICATE
    if size(pending) + size(consumed) >= 100000  return PENDING_LIMIT
    pending[k] = (H(envelope), validFrom, validFrom+12, h, h+6, h+144)
    return ACCEPT

reveal:
    if zone != "ai"                              return NAMESPACE
    k = (actor, C)
    if k absent from pending                     return NO_COMMIT
    row = pending[k]
    if h < row.matureAt                          return IMMATURE
    if name in names                             return TAKEN
    if size(names) >= 100000                     return NAME_LIMIT
    names[name] = (id(name), instance(name), actor, 0)
    remove pending[k]
    if h <= row.deadline                         consumed[k] = row.deadline
    return ACCEPT

transfer:
    if zone != "ai"                              return NAMESPACE
    if name absent from names                    return NO_NAME
    row = names[name]
    if actor != row.owner                        return AUTHORITY
    if instance(name) != row.instance            return INSTANCE
    if revision != row.revision                  return REVISION
    if row.revision == 2^53 - 1                  return REVISION_LIMIT
    names[name] = (row.id, row.instance, recipient, row.revision+1)
    return ACCEPT
```

Here `zone` is the fixed text `ai`. The six pending fields are `commitId, validFrom, deadline, included, matureAt, expiresAt`. The commit ID hashes the complete reconstructed signed envelope. A duplicate never extends a window. A consumed marker protects the original publication window only.

A commitment reserves no name. Reveal ages 6 through 144 inclusive are eligible. The first eligible valid reveal in the selected history wins, even among competitors in the same block. A later eligible competitor receives `TAKEN` and retains its pending row until expiry. Ownership has no expiry. Transfer leaves the name ID and instance unchanged and increments revision once, including a transfer to self.

## 9. State commitment and diagnostic trace

At the requested height compute one SHA-256 over the concatenation of the separately encoded rows below. Emit the first two rows exactly once, followed by all name rows, all pending rows, then all consumed rows. Sort names by ascending ASCII bytes. Sort each other table independently by unsigned lexicographic actor SPKI bytes and then C bytes. The namespace ID is lowercase hexadecimal **text**. All other identifiers and keys in these rows are byte strings.

```text
["AIPLATFORM", "EXP-3", "OPEN-REGISTRY-STATE-CANDIDATE-2", G, h]
["ai", lowercaseHex(zoneId), policy, size(names), size(pending), size(consumed)]
[1, "ai", name, id, instance, owner, revision]
[2, commitId, actor, C, validFrom, deadline, included, matureAt, expiresAt]
[3, actor, C, until]

state = H(E(row1) || E(row2) || ... || E(lastRow))
```

No outer array, delimiters, counters, block hash or trace are included beyond the listed fields. The state includes height, so an otherwise empty block can change the digest.

Initialize the diagnostic trace and event counters once per history. The following pseudocode summarizes replay. The block and transaction hashes in the trace are 32 display bytes, `vout` is the selected output index, `type` is an unsigned integer and `decision` is exact uppercase ASCII text.

```text
trace = D(["AIV1-REGTEST-DECISIONS-1", salt])
accepted = 0
refused = 0
for h = 1 through targetHeight:
    verify block, link and applicable pins
    advance to h and expire rows
    for each selected event in serialized transaction order:
        decision = authorize and apply under sections 7 and 8
        if decision == "ACCEPT"     accepted += 1
        else                        refused += 1
        trace = D([trace, h, blockHash, txIndex, txid, vout, type, decision])
verify complete input, target and source stability
compute state and return the lookup at the pinned block
```

The trace remains unchanged at heights with no selected events. Neither digest alone establishes ownership or Bitcoin history.

## 10. Forks and lookup semantics

When switching branches, discard all displaced effects, including expirations, counters, consumed guards and trace updates. Replay from genesis or restore a verified common-prefix state with the same deployment, block hash and complete replay metadata. The result MUST agree with a fresh replay. A displaced anchor invalidates this deployment for that branch. Never silently repin.

Branches sharing the anchor share a signing domain. A displaced signed operation may be included again wherever its preconditions hold. Removal does not cancel a signature. A name can have different owners at the same revision on different branches. A transaction's Bitcoin inclusion does not establish its application acceptance.

Accept only a canonical bare label for lookup. Bind results and any cache entries to the subject, profile, full Bitcoin genesis, registry genesis, height and complete block hash. Return the state digest, accepted and refused totals and one of the following historical outcomes.

* `OWNED_AT_BLOCK` carries the full owner SPKI and revision.
* `UNREGISTERED_AT_BLOCK` carries null owner and null revision. Hidden pending claims may exist.
* `UNKNOWN` means verification failed or the required history is unavailable. It conveys no ownership or availability answer.

Render byte fields in JSON as lowercase hex. A historical result retains `freshness = NOT_ESTABLISHED` and `finality = NOT_ESTABLISHED`. Rechecking an active source does not establish global freshness or permanent finality.

### 10.1 Interoperability output

A successful preview CLI read emits a JSON object. The case identifier `id` is an input label distinct from the registry identifier `id(name)`. `subject` is the bare label with `.ai` appended. The context fields are `network` (regtest), `profile`, `bitcoinGenesis`, `anchor`, `G` (registry genesis), `height`, `hash` (display block ID) and `blocksRead`. Match the complete context to the intended deployment and block. The command computes G from the supplied anchor. For this preview check G against section 2 before accepting a result.

Report `status`, `owner`, `revision`, `accepted`, `refused`, `state`, `trace`, `reasons`, `freshness` and `finality`. The reasons object maps refusal codes to positive integer counts summing to `refused`. Use an empty object if none. Compare JSON values by field, regardless of member order. Do not accept duplicate keys. Treat a failed process, timeout, incomplete result or mismatched context as UNKNOWN. Clear any previous owner for that request.

## 11. Preview corpus and reader limits

The seven checkpoints concern `polaris.ai`. Use the following independent target pairs for this exercise. Verify the provenance of these inputs before relying on any answer.

| Case | Height | Display block ID |
| --- | ---: | --- |
| a | 130 | `2b125711c537f1833e2737a3622a5f61ecf7d69d46cdd96a3ea121094f099ade` |
| b | 132 | `422c1248c1451ece8f42c0b94d1ed528c037385928a2c852a8382be6e67a511a` |
| denied | 133 | `7aade429d23366fb276783dd7a71bc85d33ce4b25e2e6b824f1bda247977a0c9` |
| acquired | 134 | `5a5230dcc2ebdbda908005ed73b491ceb22f8114cd434557053c3bb609867ed7` |
| displaced | 136 | `693d4cf6c7cd02bf30c1650ea065250c59a4682e6a15a31e05fbad6a9999fe38` |
| returned | 137 | `3a522c751e2b196135f79177e98ff59daacc6936fcb1de2cb186eba3c9f90945` |
| final | 138 | `189898c521b3b5e9cc8e657413c049d16872a8bc7d4a632fd7bfa4cbe19cd66f` |

Replay each archive independently. The case IDs are metadata. Compute all seven results before comparing them to the expected results. Acceptance for this corpus requires exact agreement at every checkpoint on height, block hash, full owner SPKI, revision, accepted count, refused count and canonical state digest. A trace or refusal histogram may help locate disagreements. The expected registry fields MUST NOT supply transition inputs.

The supplied offline reader accepts one regular file per history with one complete lowercase hexadecimal block per line, starting at height 1, LF separated and with an optional final LF. Its local ceilings are 10,000 blocks and 128 MiB (134217728 bytes) of archive text including separators. It rejects extra lines, missing records and oversized input. On success it reports `blocksRead` equal to the target height. On read failure it exits nonzero, reports `UNKNOWN` on the diagnostic channel and emits no lookup record for that input. These operational limits do not change protocol heights or application decisions.

For a same-height comparison, also take the first 130 blocks of case `b`. The display ID at 130 is `41d76d344cb79ed2fe9767f8520cc5bd34498fde2c3ec82ae8ffa1777091bb65`. The prefix through block 129 is common with case `a`. Both registrations have revision 0, but their owner keys differ. The key on this prefix of `b` equals the key at its height 132.

Agreement on seven histories covers this corpus only. It establishes no live-chain selection, wallet safety, network propagation, mainnet readiness or independent third-party approval.
