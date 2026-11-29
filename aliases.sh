#!/bin/bash

alias pb='pebble build'
alias pw='pebble wipe'
alias pc='pebble clean'
pi() {
    for plat in "$@"; do
        pebble install --emulator $plat || return 1
    done
}
pil() { pebble install --emulator $1 --logs; }
pbi() {
    pebble build || return 1
    for plat in "$@"; do
        pebble install --emulator $plat || return 1
    done
}
pbil() { pebble build && pebble install --emulator $1 --logs; }
pconf() { pebble emu-app-config --emulator $1; }
psc() { pebble screenshot --emulator $1; }
