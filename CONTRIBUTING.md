# Contributing to AIPLATFORM Protocol

[English guide](README.md) · [Русская инструкция](README_RU.md) · [Security](SECURITY.md)

The most useful contribution is a result another developer can reproduce. This preview covers historical Bitcoin regtest data only.

## Compare an independent implementation

1. Read the [deployment parameters](SPECIFICATION.md#2-deployment-and-trust-inputs) and [output contract](SPECIFICATION.md#101-interoperability-output). Use the [pinned targets](cpp/pins.tsv) for this exercise.
2. Start from an empty registry for each of the seven [block files](vectors/). Save your results before opening the reference outputs.
3. Compare the parsed fields against [the vectors](vectors/vectors.json) and [the reader output](cpp/results.ndjson). Check the complete block hash, owner key and revision. Report the first difference you can reproduce.

## Report an ordinary issue

[Open an issue](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/issues/new) in English or Russian. Include the tag or commit, operating system, compiler version, command, case ID, block hash, expected result and observed result. Use only the public test data. Remove usernames, local paths and other personal information. For a suspected security problem, follow [SECURITY.md](SECURITY.md).

## Propose a change

Work from a fresh copy of `main`. Keep documentation changes separate from changes to protocol rules. Update both guides together when a user-facing command changes. Explain the effect on existing readers and include a reproducible test for behavior changes.

Run from the repository root with the [documented tools](README.md#2-reconstruct-the-owner) and Node.js 20 or later.

```sh
set -eu
make -s -C cpp clean
make -s -C cpp check
make -s -C cpp clean
```

Update `SHA256SUMS` for the tracked files you changed. Use lowercase SHA-256, two spaces and a repository-relative path. Keep paths sorted, omit the manifest itself and map new files in [LICENSE](LICENSE). Check the result before submitting a pull request.

```sh
sha256sum --check --strict --quiet SHA256SUMS
```

## Участие на русском

Сообщения об ошибках можно писать [на русском](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/issues/new). Укажите версию, среду, команду, тестовый сценарий, хеш блока, ожидаемый и фактический результат. Для собственного клиента сначала сохраните семь ответов без подсказки, затем сравните их с эталоном. Не публикуйте личные данные и сведения об уязвимостях. Для последних используйте [закрытый порядок сообщения](SECURITY.md).

Перед отправкой изменений выполните команды выше. Если меняются инструкции, обновите обе языковые версии. Изменения правил протокола обсуждайте отдельно.
