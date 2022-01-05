#!/bin/bash

testdir=$(dirname $0)
cd $testdir

export PATH=..:$PATH

tr7i test-cases.scm >& test-cases.result
diff test-cases.reference test-cases.result
e=$?
tr7i test-ref.scm >& test-ref.result
diff test-ref.reference test-ref.result
f=$?
if test "$e" -eq 0 -a "$f" -eq 0; then
   echo SUCCESS
   exit 0
fi
echo FAILURE
exit 1
