#!/usr/bin/env bash
set -euo pipefail

# Options: -i ignore whitespace differences
IGNORE_WS=0
while getopts ":i" opt; do
  case $opt in
    i) IGNORE_WS=1 ;;
    *) ;;
  esac
done

ROOT_DIR="$(cd "$(dirname "$0")"/.. && pwd)"
BIN="$ROOT_DIR/bin/compiler"
CASES_DIR="$ROOT_DIR/testcase/lexer"
OUT_DIR="$ROOT_DIR/test_output"
mkdir -p "$OUT_DIR"

# Build first
make -C "$ROOT_DIR" -s

echo "== Lexer tests =="
PASS=0
FAIL=0
TOTAL=0

DIFF_FLAGS=("-u")
if [[ $IGNORE_WS -eq 1 ]]; then
  DIFF_FLAGS=("-u" "-b" "--strip-trailing-cr")
fi

for sy in "$CASES_DIR"/*.sy; do
  [[ -e "$sy" ]] || continue
  TOTAL=$((TOTAL+1))
  base="$(basename "$sy" .sy)"
  expect="$CASES_DIR/$base.lexer"
  actual="$OUT_DIR/$base.act"

  echo -n "[RUN] $base.sy ... "
  "$BIN" -lexer -o "$actual" "$sy" >/dev/null

  if diff "${DIFF_FLAGS[@]}" "$expect" "$actual" >"$OUT_DIR/$base.diff" 2>&1; then
    echo "OK"
    PASS=$((PASS+1))
    rm -f "$OUT_DIR/$base.diff"
  else
    echo "DIFF"
    FAIL=$((FAIL+1))
  fi
done

echo "\nSummary: PASS=$PASS  FAIL=$FAIL  TOTAL=$TOTAL"
if [[ $FAIL -gt 0 ]]; then
  echo "Diff files saved under $OUT_DIR/*.diff"
  exit 1
fi
exit 0
