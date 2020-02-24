#!/bin/bash

./scheme test-cases.scm >& test-cases.result
diff test-cases.reference test-cases.result
e=$?
test "$e" -eq 0 && echo SUCCESS || echo FAILURE
exit $e
