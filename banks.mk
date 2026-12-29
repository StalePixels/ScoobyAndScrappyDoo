# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := view rules
SP_BANK_view := 17
SP_BANK_rules := 16
SP_PAGE_NAMES := boot disk far1 far2 far3
SP_PAGE_boot := 40
SP_PAGE_disk := 41
SP_PAGE_far1 := 36
SP_PAGE_far2 := 37
SP_PAGE_far3 := 38

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_18_L=0xC000 -pragma-define:CRT_ORG_BANK_18_H=0xC000 -pragma-define:CRT_ORG_BANK_19_L=0xC000 -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_view := 
SP_ASSETS_rules := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_far1 := data/backdrop1.bin
SP_ASSETS_far2 := data/backdrop2.bin
SP_ASSETS_far3 := data/backdrop3.bin

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank view: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		$(SP_SRCS_view) -o$@

# Bank rules: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		$(SP_SRCS_rules) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@

# Page far1: 8K page 36 (first half of 16K bank 18), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_far1)),$(TMP_DIR)/page_far1.o)
$(TMP_DIR)/page_far1.o: $(call sp_lst_files,src/far1/far1.lst) $(SP_ASSETS_far1) $(DEPS) | dirs
	$(SAY) "  CC    page far1 (src/far1/far1.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18_L --constsegBANK_18_L \
		--datasegBANK_18_L --bsssegBANK_18_L \
		$(SP_SRCS_far1) -o$@

# Page far2: 8K page 37 (second half of 16K bank 18), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_far2)),$(TMP_DIR)/page_far2.o)
$(TMP_DIR)/page_far2.o: $(call sp_lst_files,src/far2/far2.lst) $(SP_ASSETS_far2) $(DEPS) | dirs
	$(SAY) "  CC    page far2 (src/far2/far2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18_H --constsegBANK_18_H \
		--datasegBANK_18_H --bsssegBANK_18_H \
		$(SP_SRCS_far2) -o$@

# Page far3: 8K page 38 (first half of 16K bank 19), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_far3)),$(TMP_DIR)/page_far3.o)
$(TMP_DIR)/page_far3.o: $(call sp_lst_files,src/far3/far3.lst) $(SP_ASSETS_far3) $(DEPS) | dirs
	$(SAY) "  CC    page far3 (src/far3/far3.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_19_L --constsegBANK_19_L \
		--datasegBANK_19_L --bsssegBANK_19_L \
		$(SP_SRCS_far3) -o$@
