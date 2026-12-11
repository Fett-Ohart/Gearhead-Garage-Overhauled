#!/bin/sh
. "$(dirname "$0")/.launchers.inc"
need_wine
say "Running the Windows unit tests. This takes a minute or two; another message shows when they are done."
wine gh_tests.exe > gh_tests-result.txt 2>&1
say "$(grep "checks," gh_tests-result.txt || echo "The tests did not finish.") 

The full result is in gh_tests-result.txt in this folder."
