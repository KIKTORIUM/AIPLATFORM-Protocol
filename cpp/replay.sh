#!/bin/sh
# Only pins and raw data enter the reader. Emit no partial batch on error.
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
evidence=${1:-"$here/../vectors"}
selection=${2:-all}
fail() { printf '%s\n' 'UNKNOWN: incomplete preview batch' >&2; exit 1; }
[ "$#" -le 2 ] || fail
case "$selection" in all) want=7 ;; final) want=1 ;; *) fail ;; esac
count=0
seen=' '
answers=''
while read -r anchor label id height tip extra; do
  [ -z "$extra" ] && [ -n "$tip" ] || fail
  case "$id" in a|b|denied|acquired|displaced|returned|final) ;; *) fail ;; esac
  case "$seen" in *" $id "*) fail ;; esac
  seen="$seen$id "
  [ "$selection" = all ] || [ "$id" = final ] || continue
  answer=$("$here/reader" "$anchor" "$label" "$id" "$height" "$tip" "$evidence/$id.hex") || exit 1
  [ -n "$answer" ] || fail
  count=$((count+1))
  answers="$answers$answer
"
done < "$here/pins.tsv"
[ "$count" -eq "$want" ] || fail
printf '%s' "$answers"
