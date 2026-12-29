# <a href="https://aiplatform.id/"><img src="docs/aiplatform.png" width="50" height="50" align="absmiddle" alt="AIplatform.id"></a> AIPLATFORM Protocol · Bitcoin L1

**Regtest** · AIV1 Developer Preview 1 · C++17

[English](README.md) · [Подписанный выпуск](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/tag/aiv1-developer-preview-1) · [Быстрый старт](#1-проверка-загрузки) · [Спецификация](SPECIFICATION.md) · [Команды клиента](cpp/README.md) · [AIplatform.id](https://aiplatform.id/)

**AIPLATFORM Protocol** определяет, как установить владельца имени по транзакциям Bitcoin L1. Клиент на C++17 воспроизводит семь тестовых историй Bitcoin regtest локально. Для этого не нужны кошелёк, узел Bitcoin, сайт, API или готовый индекс.

**Кому принадлежало имя `polaris.ai` на высоте 138?** В истории `final` ключ владельца заканчивается на **`fec354a1`**, ревизия **2**. Для проверки сравните [полные значения](#2-определение-владельца). По одному окончанию ключа определить владельца нельзя.

**Только чтение · Только Bitcoin regtest.** В этой версии нельзя зарегистрировать, передать или продать имя. Профиль не даёт прав на домены `.ai` в DNS. Подключения к основной сети Bitcoin нет.

## 1. Проверка загрузки

Сохраните три [файла выпуска](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/tag/aiv1-developer-preview-1) в одну папку. Откройте в ней терминал Linux x86-64 с GnuPG и GNU coreutils. В Windows выполняйте команды в среде Linux, например в Ubuntu через WSL 2.

**[Подписанный ZIP](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/AIPLATFORM-AIV1-Developer-Preview-1.zip)** · [Отдельная подпись](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/AIPLATFORM-AIV1-Developer-Preview-1.zip.asc) · [Открытый ключ](https://github.com/KIKTORIUM/AIPLATFORM-Protocol/releases/download/aiv1-developer-preview-1/KIKTOR-release-public.asc)

Подпись относится только к приложенному ZIP. Она не распространяется на автоматические архивы GitHub и обновления ветки `main`. Берите файл `SHA256SUMS` из той же копии, которую проверяете.

```sh
set -eu
zip=AIPLATFORM-AIV1-Developer-Preview-1.zip
sha=cc72de5b7fdbfd5d570ff4da1d3c02891d169b89ab808b0718b331d7c10274e8
printf '%s  %s\n' "$sha" "$zip" | sha256sum --check --strict
keyring=$(mktemp -d)
gpg --homedir "$keyring" --no-options --batch \
    --show-keys --fingerprint KIKTOR-release-public.asc
```

Убедитесь, что показан один открытый сертификат. Сверьте весь отпечаток по независимому каналу KIKTOR. Одной этой страницы для подтверждения ключа недостаточно.

**KIKTOR Protocol Releases**

`838C AB5A B29F F4A2 88E4  0777 23E1 314E 5DEF 34AE`

Если контрольная сумма и отпечаток совпали, продолжайте в том же терминале.

```sh
gpg --homedir "$keyring" --no-options --batch \
    --dearmor --output "$keyring/release.gpg" \
    KIKTOR-release-public.asc
gpg --homedir "$keyring" --no-options --batch \
    --no-default-keyring --keyring "$keyring/release.gpg" \
    --no-auto-key-retrieve --verify "$zip.asc" "$zip"
```

Проверьте подпись, её автора, сроки действия и сведения об отзыве. Подпись должна принадлежать подтверждённому ключу или его подключу для подписи. При ошибке или нехватке данных остановитесь. Ключ KIKTOR подтверждает происхождение выпуска и не даёт власти над именами.

## 2. Определение владельца

Распакуйте проверенный ZIP в новую папку. Откройте терминал в каталоге с `SHA256SUMS` под обычной учётной записью.

**Для сборки** нужны Linux x86-64, GNU Make, g++ с C++17, оболочка POSIX, coreutils и `libsodium.so.23`. Если для установленной библиотеки нужен флаг `-lsodium`, сначала выполните `make -s -C cpp clean` и добавляйте `SODIUM=-lsodium` к командам сборки. Скрипты ничего не устанавливают.

```sh
set -eu
sha256sum --check --strict --quiet SHA256SUMS
make -s -C cpp lookup
```

При успехе проверка контрольных сумм ничего не печатает. Клиент читает [параметры целевого блока](cpp/pins.tsv) и [138 блоков](vectors/final.hex), затем выводит одну строку JSON. После расчёта сравните эти поля ответа с примером.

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
<summary>Полный хеш блока, ключ владельца и состояние</summary>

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

## 3. Смена ветки и передача имени

![Две истории polaris.ai совпадают до блока 129. На высоте 130 в одной ветке имя получает ключ A, а в другой ключ B.](docs/fork-130.svg)

На высоте 129 имя ещё не зарегистрировано. На высоте 130 обе ветки показывают ревизию 0, но ключи владельцев различаются. На схеме взяты первые 130 блоков из файла `b`. В таблице приведён результат для всего файла из 132 блоков. На схеме ключи и хеши сокращены. Всегда сверяйте полный хеш блока.

```sh
make -s -C cpp replay
```

Для каждой строки клиент заново восстанавливает реестр. У историй есть общие блоки и альтернативные ветки. Обрабатывайте файлы по отдельности. Буквы **A** и **B** обозначают ключи владельцев из историй `a` и `b`.

| История | Высота | Ключ | Ревизия | Что произошло |
| --- | ---: | :---: | ---: | --- |
| `a` | 130 | A | 0 | Первая ветка |
| `b` | 132 | B | 0 | Другая ветка |
| `denied` | 133 | B | 0 | Конкурирующая заявка отклонена |
| `acquired` | 134 | A | 1 | B передал имя A |
| `displaced` | 136 | B | 0 | На этой ветке передачи нет |
| `returned` | 137 | A | 1 | Передача к A снова видна |
| `final` | 138 | B | 2 | A передал имя B |

Для дополнительных проверок нужны Node.js 20 или новее и право записи в каталог сборки. Достаточно встроенных модулей.

```sh
make -s -C cpp check
make -s -C cpp clean
```

Проверьте, что прошли 104 модульные проверки, совпали результаты для семи историй и успешно завершились поиск отсутствующего имени и 16 отрицательных сценариев. Для воспроизведения схемы тест берёт первые 130 блоков из `b`. При несовпадении хеша ветки клиент должен скрыть владельца. Последняя команда удаляет два собранных исполняемых файла.

## Как написать совместимый клиент

1. Возьмите [параметры реестра](SPECIFICATION.md#2-deployment-and-trust-inputs), [хеши целевых блоков](cpp/pins.tsv) и семь [файлов с блоками](vectors/). Заранее подтвердите опорный и целевой блоки независимо от проверяемой истории.
2. Применяйте [правила реестра](SPECIFICATION.md#8-ordered-registry-transitions) в порядке блоков. Сохраните все семь ответов до открытия эталонов.
3. Сопоставьте [обязательные поля](SPECIFICATION.md#101-interoperability-output) с [vectors.json](vectors/vectors.json) и [results.ndjson](cpp/results.ndjson). Сверяйте ключи, хеши и счётчики целиком.

| Результат | Что можно показать |
| --- | --- |
| `OWNED_AT_BLOCK` | Ключ владельца и ревизию на проверенном блоке. |
| `UNREGISTERED_AT_BLOCK` | На этом блоке записи нет. Заявка ещё может ожидать раскрытия. |
| `UNKNOWN` | Код выхода 1, диагностика в stderr, stdout пуст. Скройте прежнего владельца и не объявляйте имя свободным. |

Клиент проверяет структуру блоков, связь заголовков, корни деревьев Меркла и подписи AIV1. Bitcoin хранит историю транзакций. Правила AIV1 определяют владельца. Для выбора действующей ветки и полной проверки Bitcoin, включая скрипты и неизрасходованные выходы, нужен отдельный валидирующий узел. Исторический ответ не доказывает, кто сейчас контролирует ключ, и не устанавливает окончательность.

Клиент на C++ работает отдельно от программы записи в реестр. У авторов был доступ к эталонным результатам. Совпадение на этих примерах подтверждает воспроизводимость. Независимая сертификация не заявлена.

## Участие в проекте

[Проверка совместимости и обратная связь](CONTRIBUTING.md) · [Безопасность](SECURITY.md)

[AIplatform.id](https://aiplatform.id/) объединяет сервисы экосистемы. Для проверки истории имён портал не нужен.

© 2026 KIKTOR · [Код · MIT](LICENSES/MIT.txt) · [Документация · CC BY 4.0](LICENSES/CC-BY-4.0.txt) · [Тестовые данные · CC0 1.0](LICENSES/CC0-1.0.txt) · [Карта лицензий](LICENSE)
