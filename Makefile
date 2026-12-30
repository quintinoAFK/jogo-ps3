include $(PSL1GHT)/ppu_rules

FLAGS = -O2 -Wall -mcpu=cell $(MACHDEP) -I$(PSL1GHT)/ppu/include
LIBS = -L$(PSL1GHT)/ppu/lib -lio -lsysutil -lrt -llv2

all: jogo.self

jogo.elf: source/main.c ; $(CC) $(FLAGS) $< $(LIBS) -o $@
