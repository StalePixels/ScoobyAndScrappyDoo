; sp.py asset: data/backdrop1.bin
; symbol: backdrop1
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove backdrop1 far1
; backdrop1 is the first byte of data/backdrop1.bin. No length is stored after the data.

SECTION BANK_18_L

PUBLIC _backdrop1

_backdrop1:
    BINARY "../../data/backdrop1.bin"
