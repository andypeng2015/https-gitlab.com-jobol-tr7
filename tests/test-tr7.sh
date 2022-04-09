#!/bin/bash

testdir=$(dirname $0)
cd $testdir

export PATH=..:$PATH
export TR7_LIB_PATH=$(dirname $PWD)

success=true
for t in test-*.scm; do
  u=${t#test-}
  u=${u%.scm}
  if echo $TSTEXCL | grep -q "\\<$u\\>"; then
    echo skip $t
  else
    echo test $t
    refe=${t%.scm}.reference
    resu=${t%.scm}.result
    tr7i $t >& $resu
    diff $refe $resu || success=false
  fi
done
if $success; then
   echo SUCCESS
   exit 0
fi
echo FAILURE
exit 1
