#!/bin/bash

./scheme test-cases.scm >& test-cases.result
diff test-cases.reference test-cases.result
e=$?
./scheme < ref.scm >& ref.resu
diff ref.ref ref.resu
f=$?
if test "$e" -eq 0 -a "$f" -eq 0; then
   echo SUCCESS
   exit 0
fi
echo FAILURE
exit 1
