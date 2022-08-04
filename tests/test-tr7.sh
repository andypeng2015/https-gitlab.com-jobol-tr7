#!/bin/sh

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
    echo "***" tr7i $t
    refe=${t%.scm}.reference
    resu=${t%.scm}.result
    tr7i $t > $resu 2>&1
    sed '/^gc\./d' $refe > $refe.nogc
    sed '/^gc\./d' $resu > $resu.nogc
    diff $refe.nogc $resu.nogc || success=false
    rm $refe.nogc $resu.nogc
  fi
done
if $success; then
   echo SUCCESS
   exit 0
fi
echo FAILURE
exit 1
