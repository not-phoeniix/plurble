#!/bin/bash

alias pb='pebble build'
pi() { pebble install --emulator $1; }
pbi() { pebble build && pebble install --emulator $1; }
pc() { pebble emu-app-config --emulator $1; }
psc() { pebble screenshot --emulator $1; }
