# AIV1 historical reader · CLI

Run from this directory with C++17, GNU Make and libsodium under Linux x86-64. The default links to the local shared library `libsodium.so.23`. For an installation with the development linker name, use `make clean` followed by `make SODIUM=-lsodium`. No network, wallet, database or backend is used.

## One history

```sh
set -eu
make -s reader
./reader 3c3a8decd04944f210121148dbdb2645cf40559f29894ba86ef58e8d88645376 polaris final 138 189898c521b3b5e9cc8e657413c049d16872a8bc7d4a632fd7bfa4cbe19cd66f ../vectors/final.hex
```

Arguments in order are the complete deployment anchor in display hex, bare label, case ID, height, target display block ID and path to a regular file. The first five columns of [pins.tsv](pins.tsv) are tab-separated arguments. Case IDs follow the bare label syntax but do not affect the registry. The file holds one complete block per line in lowercase hex from height 1 to the target. Use LF, including an optional final LF. The CLI limits each input to 10,000 blocks and 128 MiB of text.

- Exit 0 yields one JSON line for a verified history. Validate all context fields against the request and the descriptor in [section 2](../SPECIFICATION.md#2-deployment-and-trust-inputs). The reader verifies the block at height 120 and derives G from the caller's anchor. Do not take the expected anchor or target from an untrusted input.
- Exit 1 indicates UNKNOWN on stderr and no lookup on stdout. Withhold the previous owner on any failed read. An application refusal inside a valid history is counted and replay continues.
- A verified absence yields null owner and revision. This is not a reservation or an availability promise.

## Test interface

`make -s lookup` reads the final case. `make -s replay` buffers all seven results until all reads succeed. Both commands work without Node.js. Add `EVIDENCE=/absolute/path/to/vectors` for a local copy of the same corpus.

`make -s check` also needs Node.js 20+ and a writable build directory. It runs unit tests and then reads all histories before opening the expected results. The harness compares the core fields in [vectors.json](../vectors/vectors.json) and checks the C++ output byte for byte against [results.ndjson](results.ndjson). Independent implementations compare parsed fields. The harness also tests absent labels, malformed inputs, a same-height fork and a mismatched branch pin. Run `make -s clean` to remove compiled binaries.

The reader verifies selected block and transaction structure, header links, regtest work, transaction Merkle roots, witness commitments and application decisions, including signatures. It does not choose the active chain or provide full Bitcoin consensus validation. It cannot prove possession of a private key.
