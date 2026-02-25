#!/bin/bash
# simple test harness
set -e
cd "$(dirname "$0")"

EXE=./reversible

# compile first
make

echo "Running reversible programs:" 
for prog in *.rev; do
    if [ "$prog" = "run_tests.sh" ]; then continue; fi
    if [ "$prog" = "irrev.rev" ]; then continue; fi
    echo "  $prog";
    $EXE "$prog"
done
echo "  array_test.rev";
$EXE array_test.rev

echo "Dumping circuits for a sample file:";
$EXE test.rev --dump

echo "Semantic error test (should abort):";
set +e
if $EXE irrev.rev 2>/dev/null; then
    echo "ERROR: irreversible program did not fail";
    exit 1;
else
    echo "irreversible program correctly failed";
fi
set -e

echo "All tests completed"