# AIPLATFORM Protocol · AIV1 Developer Preview 1

**Bitcoin regtest · Historical owner lookup · C++17**  
[Русская инструкция](README_RU.md) · [Replay specification](SPECIFICATION.md) · [Reader interface](cpp/README.md) · [Licenses](LICENSE)

Who held `polaris.ai` at block 138 of the supplied test history? Compile a small reader and replay the raw blocks locally. It starts with empty registry tables. No KIKTOR CORE installation, Bitcoin daemon, wallet, network, account, API, private repository or prebuilt registry index is needed.

The test suffix `.ai` belongs only to this experiment. No DNS rights, real registrations or sales are offered. This is a read-only preview.

## 1. Verify the download

For a signed release use the specifically attached **AIPLATFORM-AIV1-Developer-Preview-1.zip**, its detached signature and the public certificate. Git hosting services may build different automatic source archives. Confirm the full primary key fingerprint through an independent channel controlled by KIKTOR. Before extraction, run in the directory containing those three files, using GnuPG on Linux.

```sh
set -eu
keyring=$(mktemp -d)
gpg --homedir "$keyring" --no-options --batch --show-keys --fingerprint KIKTOR-release-public.asc
```

Stop if there is no independently trusted fingerprint or the file contains anything other than the expected public certificate. After comparing the full fingerprint, continue in the same shell.

```sh
gpg --homedir "$keyring" --no-options --batch --dearmor --output "$keyring/release.gpg" KIKTOR-release-public.asc
gpg --homedir "$keyring" --no-options --batch --no-default-keyring --keyring "$keyring/release.gpg" --no-auto-key-retrieve --verify AIPLATFORM-AIV1-Developer-Preview-1.zip.asc AIPLATFORM-AIV1-Developer-Preview-1.zip
```

Require a valid signature under the confirmed primary key or its authorized signing subkey. Check the signer, validity and any revocation information. Failures or missing assets leave the origin unverified. A review copy without these assets is unsigned. The signer authenticates distribution only. A release key cannot change a registry record.

## 2. Reconstruct the owner

Extract the ZIP into a new directory. Open a terminal in the folder containing this README. Use an ordinary account on Linux x86-64 with GNU Make, g++ with C++17, a POSIX shell, coreutils and libsodium. The default link target is `libsodium.so.23`. With another development installation add `SODIUM=-lsodium` to make commands after cleaning. The scripts do not install packages.

```sh
set -eu
sha256sum --check --strict --quiet SHA256SUMS
make -s -C cpp lookup
```

The first command checks local file integrity relative to the manifest. Only the reader, the matching pin in [cpp/pins.tsv](cpp/pins.tsv) and [vectors/final.hex](vectors/final.hex) supply the lookup. Compare the JSON response **after** replay.

| Field | Expected value |
|---|---|
| subject | `polaris.ai` |
| network, status | `regtest`, `OWNED_AT_BLOCK` |
| height, blocksRead, revision | 138, 138, 2 |
| hash | `189898c521b3b5e9cc8e657413c049d16872a8bc7d4a632fd7bfa4cbe19cd66f` |
| G | `445713dd3918d357b6694c00cdde2476f274fa09a66f555b1224003e12dd4fd9` |
| owner (public SPKI) | `302a300506032b6570032100b7ad437caf4ed779cb438585ad8fe4bcaf422c20efd2c369279b0716fec354a1` |
| state | `92bd08d19df5e2e2bb4797f4a88db6cf6633c02b82ee896c1b22671f24786cb5` |
| accepted, refused | 5, 1 |
| freshness, finality | both `NOT_ESTABLISHED` |

## 3. Compare forks and transfers

```sh
make -s -C cpp replay
```

Each line is an independent read from genesis. The seven files share blocks. They are alternative histories and checkpoints, not one chain to concatenate. A and B denote the full owner keys returned for the first and second rows.

| Case | Height | Owner | Revision | Observation |
|---|---:|:---:|---:|---|
| a | 130 | A | 0 | First branch |
| b | 132 | B | 0 | Other branch |
| denied | 133 | B | 0 | Competing reveal refused |
| acquired | 134 | A | 1 | Transfer to A |
| displaced | 136 | B | 0 | Branch without that transfer |
| returned | 137 | A | 1 | Transfer restored |
| final | 138 | B | 2 | Second transfer |

The optional comparison suite needs Node.js 20+ with built-in modules only. Run it in a writable directory.

```sh
make -s -C cpp check
make -s -C cpp clean
```

The suite also truncates the **copy in memory** of history b to height 130 and tests two owners at the same height and revision. Mismatched pins must return no owner. A missing or unverifiable history means UNKNOWN. Never reuse an older answer or infer that a name is free.

## Write another reader

Use [the specification](SPECIFICATION.md), the pins and the seven hex files. Save your own answers before consulting [vectors.json](vectors/vectors.json) or [results.ndjson](cpp/results.ndjson). Compare complete fields, including the key, deployment, block and state. The included C++ reader is separate from the registry writer. Its authors could see reference data. No third-party certification is claimed.

These test captures define a fixed historical exercise. They do not establish the live Bitcoin chain, freshness, ownership of a private key or finality. The reader does not validate Bitcoin scripts or the UTXO set. To answer a live query a separate validating node and active-chain checks are required. Mainnet and paid registration are out of scope.

© 2026 KIKTOR · [License map](LICENSE)
