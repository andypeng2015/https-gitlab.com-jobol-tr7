#!/bin/sh

./tr7i extr.scm | grep I: | sort | uniq -c | sort -n > extr.i
