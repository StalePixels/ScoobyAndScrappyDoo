; sp.py asset: data/backdrop3.bin
; symbol: backdrop3
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove backdrop3 far3
; backdrop3 is the first byte of data/backdrop3.bin. No length is stored after the data.

SECTION BANK_19_L

PUBLIC _backdrop3

_backdrop3:
    BINARY "../../data/backdrop3.bin"
