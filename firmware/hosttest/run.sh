#!/bin/sh
# PC-side test of the split65 key map, Fn layer and right-half detect. Needs gcc.
cd "$(dirname "$0")"
S=../split65/Core
gcc -O1 -w -DCFG_TUSB_MCU=OPT_MCU_NONE -I$S/Inc -I../lib/tinyusb/src \
  test.c $S/Src/keyboard.c $S/Src/hid.c $S/Src/config.c -o /tmp/split65_hosttest && /tmp/split65_hosttest
