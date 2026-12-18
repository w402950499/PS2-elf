# DINO BRAWL - PS2 原生自制程序（ELF）
# 注意：此项目在编写机上没有 PS2SDK，尚未编译验证。

EE_BIN = dinobrawl.elf
EE_OBJS = src/main.o

# gsKit 可能装在 ps2sdk/ports 下，也可能单独装在 $PS2DEV/gsKit 下，按实际位置调整。
EE_INCS += -I$(PS2SDK)/ports/include -I$(PS2DEV)/gsKit/include
EE_LDFLAGS += -L$(PS2SDK)/ports/lib -L$(PS2DEV)/gsKit/lib
EE_LIBS = -lgsKit -lpad -ldma -lgraph -ldraw -lpacket -lmath3d -lm -lc -ldebug

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
