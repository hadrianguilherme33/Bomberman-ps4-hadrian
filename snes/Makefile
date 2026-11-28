ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error Set PVSNESLIB_HOME)
endif
export ROMNAME := master-bomberman-v016
export ROMTITLE := MASTER BOMBERMAN
export ROMSIZE := 09
export COUNTRY := 01
include $(PVSNESLIB_HOME)/devkitsnes/snes_rules
.PHONY: all
all: buildWithSummary
buildActual: $(OBJS) $(ROMNAME).sfc

.PRECIOUS: %.asm %.ps
