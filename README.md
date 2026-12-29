# AIPLATFORM Protocol (Bitcoin L1)

**AIV1 Developer Preview 1** · Bitcoin regtest only · Read-only · C++17

[Signed release](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/tag/aiv1-developer-preview-1) · [Quick start](#1-verify-the-download) · [Specification](SPECIFICATION.md) · [Reader CLI](cpp/README.md) · [Русский](README_RU.md)

**Verify name ownership directly from Bitcoin blocks.** Replay seven test histories offline to see which public key owned `polaris.ai` at a given block and how transfers changed the record. The C++ reader starts with an empty registry. You need no wallet, website, API, Bitcoin node or prebuilt index.

![Two histories for polaris.ai share blocks 1 through 129. At height 130 one assigns the name to key A and the other to key B.](docs/fork-130.svg)

**Why the block hash matters.** At height 129, `polaris.ai` is unregistered. At height 130, both branches show revision 0, yet the owners differ. Match the full block hash before displaying an owner. The diagram shortens hashes and public keys for readability.

This preview reads test histories only. It cannot register, transfer or sell names. The experimental `.ai` suffix grants no DNS rights. Mainnet is disabled.

## 1. Verify the download

Download all three files from [Developer Preview 1](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/tag/aiv1-developer-preview-1) into one directory.

**[Signed ZIP](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/AIPLATFORM-AIV1-Developer-Preview-1.zip)** · [Detached signature](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/AIPLATFORM-AIV1-Developer-Preview-1.zip.asc) · [Public key](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/KIKTOR-release-public.asc)

The signature covers the attached ZIP exactly. GitHub's automatic source archives and updates to `main` are outside that signature. Each copy has its own `SHA256SUMS`. Keep the files from each copy together.

<details>
<summary>ZIP checksum and release key fingerprint</summary>

- ZIP SHA-256: `cc72de5b7fdbfd5d570ff4da1d3c02891d169b89ab808b0718b331d7c10274e8`
- KIKTOR Protocol Releases: `838C AB5A B29F F4A2 88E4  0777 23E1 314E 5DEF 34AE`

</details>

Before extracting, confirm the complete fingerprint through an independent KIKTOR channel. This page alone cannot establish trust in a key. With GnuPG on Linux, run the following in the download directory.

```sh
set -eu
keyring=$(mktemp -d)
gpg --homedir "$keyring" --no-options --batch --show-keys --fingerprint KIKTOR-release-public.asc
```

Stop unless you see exactly one public certificate and the full fingerprint matches the independently confirmed value. Continue in the same shell.

```sh
gpg --homedir "$keyring" --no-options --batch --dearmor --output "$keyring/release.gpg" KIKTOR-release-public.asc
gpg --homedir "$keyring" --no-options --batch --no-default-keyring --keyring "$keyring/release.gpg" --no-auto-key-retrieve --verify AIPLATFORM-AIV1-Developer-Preview-1.zip.asc AIPLATFORM-AIV1-Developer-Preview-1.zip
```

Require a valid signature from the confirmed key or its authorized signing subkey. Check the signer, expiration and revocation status. Stop if anything is missing or unverifiable. The KIKTOR release key authenticates this distribution. It gives no authority over names.

## 2. Reconstruct the owner

Extract the verified ZIP to a new directory. Open a terminal next to `SHA256SUMS` as an ordinary user.

**Build requirements:** Linux x86-64, GNU Make, g++ with C++17, a POSIX shell, coreutils and `libsodium.so.23`. If your development package uses `-lsodium`, run `make -s -C cpp clean` first and add `SODIUM=-lsodium` to the build commands. No packages are installed by the scripts.

```sh
set -eu
sha256sum --check --strict --quiet SHA256SUMS
make -s -C cpp lookup
```

The checksum check is silent on success. The reader uses [the pinned target](cpp/pins.tsv) and [138 raw blocks](vectors/final.hex) to produce one JSON line. After replay, compare these fields from the result.

```json
{
  "subject": "polaris.ai",
  "status": "OWNED_AT_BLOCK",
  "height": 138,
  "revision": 2,
  "accepted": 5,
  "refused": 1,
  "freshness": "NOT_ESTABLISHED",
  "finality": "NOT_ESTABLISHED"
}
```

<details>
<summary>Full identifiers for the final lookup</summary>

```text
hash
189898c521b3b5e9cc8e657413c049d16872a8bc7d4a632fd7bfa4cbe19cd66f

G
445713dd3918d357b6694c00cdde2476f274fa09a66f555b1224003e12dd4fd9

owner
302a300506032b6570032100b7ad437caf4ed779cb438585ad8fe4bcaf422c20efd2c369279b0716fec354a1

state
92bd08d19df5e2e2bb4797f4a88db6cf6633c02b82ee896c1b22671f24786cb5
```

</details>

## 3. Compare forks and transfers

```sh
make -s -C cpp replay
```

Each row starts from an empty registry. The files share blocks and describe alternative histories. Read them separately. **A** and **B** stand for the complete public keys in the first two results.

| Case | Height | Key | Revision | Observation |
| --- | ---: | :---: | ---: | --- |
| `a` | 130 | A | 0 | First branch |
| `b` | 132 | B | 0 | Alternate branch |
| `denied` | 133 | B | 0 | Competing reveal refused |
| `acquired` | 134 | A | 1 | B transferred the name to A |
| `displaced` | 136 | B | 0 | This branch omits the transfer |
| `returned` | 137 | A | 1 | The transfer to A is present again |
| `final` | 138 | B | 2 | A transferred the name to B |

The optional suite needs Node.js 20+ and a writable build directory. It uses built-in modules only.

```sh
make -s -C cpp check
make -s -C cpp clean
```

Expect 104 unit assertions, seven matching histories, an absence lookup and 16 negative checks. The suite also reads the first 130 blocks of case `b` to reproduce the diagram. A valid history paired with the other branch's hash must produce no owner. The final command removes the two compiled binaries.

## Build a compatible reader

1. Start with the [deployment and trust inputs](SPECIFICATION.md#2-deployment-and-trust-inputs), [target hashes](cpp/pins.tsv) and seven [block files](vectors/). Establish the anchor and target independently of the blocks you are checking.
2. Apply [the registry rules](SPECIFICATION.md#8-ordered-registry-transitions) in block order. Save the results for all seven histories before opening the reference answers.
3. Compare the [required fields](SPECIFICATION.md#101-interoperability-output) with [vectors.json](vectors/vectors.json) and [results.ndjson](cpp/results.ndjson). Match the full keys, hashes and counters.

| Result | What a client can show |
| --- | --- |
| `OWNED_AT_BLOCK` | The owner key and revision at the verified block. |
| `UNREGISTERED_AT_BLOCK` | No record at that block. A pending claim may exist. |
| `UNKNOWN` | No answer. Clear the previous owner for this query and withhold any availability claim. |

The reader checks block structure, hash links, commitments and AIV1 signatures. Bitcoin supplies transaction history. AIV1 defines the ownership rules. Live chain selection and full Bitcoin validation, including scripts and the UTXO set, require a separate validating node. Historical replay establishes neither current control of a key nor finality.

The C++ reader runs separately from the registry writer. Its authors had access to reference data. Matching this corpus is a reproducibility check. No third-party certification is claimed.

---

© 2026 KIKTOR · [Code · MIT](LICENSES/MIT.txt) · [Documentation · CC BY 4.0](LICENSES/CC-BY-4.0.txt) · [Test data · CC0 1.0](LICENSES/CC0-1.0.txt) · [License map](LICENSE)
