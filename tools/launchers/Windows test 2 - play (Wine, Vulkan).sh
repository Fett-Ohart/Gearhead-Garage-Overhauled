#!/bin/sh
. "$(dirname "$0")/.launchers.inc"
need_wine
wine gearhead.exe
say "Closed. What happened is in userdata/gearhead.log (please send it, with a screenshot if something looked wrong)."
