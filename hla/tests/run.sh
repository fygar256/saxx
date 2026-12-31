#!/bin/sh
# HLA の例題を組んで実行し、出力を *.out と比べる。使い方: hla/tests/run.sh <axx のディレクトリ>
export AXX=${1:?axx のディレクトリを指定してください}; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; ng=0
for f in "$D"/*.hla; do n=$(basename "$f" .hla)
  if "$D/../hlasx" "$f" "$W/$n" && { "$W/$n" > "$W/out"; [ $? -lt 124 ]; } && cmp -s "$W/out" "$D/$n.out"; then echo "OK $n"; else echo "NG $n"; diff "$W/out" "$D/$n.out" | head -20; ng=1; fi
done; exit $ng
