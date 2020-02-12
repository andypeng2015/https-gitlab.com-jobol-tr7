#!/bin/bash

./scheme test-cases.scm | diff - test-cases.result

