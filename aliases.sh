#!/bin/bash

alias pb='pebble build'
alias pw='pebble wipe'
alias pc='pebble clean'
pi() { pebble install --emulator $1; }
pil() { pebble install --emulator $1 --logs; }
pbi() { pebble build && pebble install --emulator $1; }
pbil() { pebble build && pebble install --emulator $1 --logs; }
pconf() { pebble emu-app-config --emulator $1; }
psc() { pebble screenshot --emulator $1; }
