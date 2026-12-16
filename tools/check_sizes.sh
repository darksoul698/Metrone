#!/bin/sh
# Regra da casa: main <= 150 linhas, nenhum arquivo > 600.
set -e
cd "$(dirname "$0")/.."
fail=0
for f in $(find src tests shaders -type f | sort); do
  n=$(wc -l < "$f")
  printf "%5d  %s\n" "$n" "$f"
  if [ "$n" -gt 600 ]; then echo "ACIMA DE 600: $f"; fail=1; fi
done
main=$(wc -l < src/main.cpp)
if [ "$main" -gt 150 ]; then echo "main acima de 150: $main"; fail=1; fi
exit $fail
