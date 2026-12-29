# <a href="https://aiplatform.id/"><img src="docs/aiplatform.png" width="50" height="50" align="absmiddle" alt="AIplatform.id"></a> AIPLATFORM Protocol · Bitcoin L1

**Regtest** · AIV1 Developer Preview 1 · C++17

[Русский](README_RU.md) · [Signed release](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/tag/aiv1-developer-preview-1) · [Quick start](#1-verify-the-download) · [Specification](SPECIFICATION.md) · [Reader CLI](cpp/README.md) · [AIplatform.id](https://aiplatform.id/)

**AIPLATFORM Protocol** defines how to determine name ownership from Bitcoin L1 transactions. This C++17 reader replays seven Bitcoin regtest histories offline. No wallet, node, website, API or prebuilt index is required.

**Who owned `polaris.ai` at block 138?** In the `final` history, the owner key ends in **`fec354a1`** at revision **2**. Use the [full identifiers](#2-reconstruct-the-owner) to verify your result. A key suffix alone cannot identify the owner.

**Read-only · Bitcoin regtest only.** This preview cannot register, transfer or sell names. It grants no DNS rights to `.ai` and has no mainnet connection.

## 1. Verify the download

Save the three [release files](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/tag/aiv1-developer-preview-1) in one folder. On Linux x86-64, open a shell there with GnuPG and GNU coreutils available. On Windows, run these commands inside a Linux environment such as Ubuntu on WSL 2.

**[Signed ZIP](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/AIPLATFORM-AIV1-Developer-Preview-1.zip)** · [Detached signature](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/AIPLATFORM-AIV1-Developer-Preview-1.zip.asc) · [Public key](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/KIKTOR-release-public.asc)

The signature covers the attached ZIP only. GitHub's automatic source archives and later changes to `main` are outside its scope. Always use the `SHA256SUMS` file from the same copy.

```sh
set -eu
zip=AIPLATFORM-AIV1-Developer-Preview-1.zip
sha=cc72de5b7fdbfd5d570ff4da1d3c02891d169b89ab808b0718b331d7c10274e8
printf '%s  %s\n' "$sha" "$zip" | sha256sum --check --strict
keyring=$(mktemp -d)
gpg --homedir "$keyring" --no-options --batch \
    --show-keys --fingerprint KIKTOR-release-public.asc
```

Check for one public certificate and confirm the full fingerprint through an independent KIKTOR channel. This page alone cannot establish trust in the key.

**KIKTOR Protocol Releases**

`838C AB5A B29F F4A2 88E4  0777 23E1 314E 5DEF 34AE`

If the checksum and fingerprint match, continue in the same shell.

```sh
gpg --homedir "$keyring" --no-options --batch \
    --dearmor --output "$keyring/release.gpg" \
    KIKTOR-release-public.asc
gpg --homedir "$keyring" --no-options --batch \
    --no-default-keyring --keyring "$keyring/release.gpg" \
    --no-auto-key-retrieve --verify "$zip.asc" "$zip"
```

Require a valid signature by the confirmed key or its authorized signing subkey. Check the signer, expiration and revocation status. Stop if any check fails or is inconclusive. This key authenticates releases and gives no authority over names.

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
<summary>Full block hash, owner key and state</summary>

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

![Two histories for polaris.ai share blocks 1 through 129. At height 130 one assigns the name to key A and the other to key B.](docs/fork-130.svg)

At height 129, the name is unregistered. At height 130, both branches show revision 0 with different owners. The diagram uses the first 130 blocks of case `b`. Its table row covers all 132 blocks. Hashes and keys in the diagram are abbreviated. Always match the full block hash.

```sh
make -s -C cpp replay
```

Each row starts from an empty registry. The files share blocks and describe alternative histories. Read them separately. **A** and **B** identify the owner keys from cases `a` and `b`.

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
| `UNKNOWN` | Exit 1, diagnostic on stderr, empty stdout. Clear the previous owner and withhold any availability claim. |

The reader checks block structure, hash links, commitments and AIV1 signatures. Bitcoin supplies transaction history. AIV1 defines the ownership rules. Live chain selection and full Bitcoin validation, including scripts and the UTXO set, require a separate validating node. Historical replay establishes neither current control of a key nor finality.

The C++ reader runs separately from the registry writer. Its authors had access to reference data. Matching this corpus is a reproducibility check. No third-party certification is claimed.

## Participate

[Compare implementations and contribute](CONTRIBUTING.md) · [Report a security concern](SECURITY.md)

[AIplatform.id](https://aiplatform.id/) is the ecosystem portal. The reader works independently of the portal.

© 2026 KIKTOR · [Code · MIT](LICENSES/MIT.txt) · [Documentation · CC BY 4.0](LICENSES/CC-BY-4.0.txt) · [Test data · CC0 1.0](LICENSES/CC0-1.0.txt) · [License map](LICENSE)
