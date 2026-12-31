include $(PSL1GHT)/ppu_rules

.RECIPEPREFIX = >
.DEFAULT_GOAL := jogo.self

jogo.elf: main.o
> $(CC) main.o $(MACHDEP) -L$(LIBPSL1GHT_LIB) -lrsx -lgcm_sys -lio -lsysutil -lrt -llv2 -lm -o $@

main.o: source/main.c
> $(CC) -O2 -Wall $(MACHDEP) -I$(LIBPSL1GHT_INC) -c $< -o $@
