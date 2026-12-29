; sp.py asset: data/backdrop2.bin
; symbol: backdrop2
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove backdrop2 far2
; backdrop2 is the first byte of data/backdrop2.bin. No length is stored after the data.

SECTION BANK_18_H

PUBLIC _backdrop2

_backdrop2:
    BINARY "../../data/backdrop2.bin"
