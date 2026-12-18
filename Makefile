# DINO BRAWL - PS2 原生自制程序（ELF）
# 注意：此项目尚未在 PCSX2 或真机运行验证。

EE_BIN = dinobrawl.elf
EE_OBJS = src/main.o

# 镜像 ps2dev/ps2dev 里 gsKit 装在 $PS2DEV/gsKit，库名为 libgskit.a / libgskit_toolkit.a / libdmakit.a
EE_INCS += -I$(PS2SDK)/ports/include -I$(PS2DEV)/gsKit/include
EE_LDFLAGS += -L$(PS2SDK)/ports/lib -L$(PS2DEV)/gsKit/lib
EE_LIBS = -lgskit -lgskit_toolkit -ldmakit -lpad -lgraph -ldraw -lpacket -lmath3d -ldma -lm -lc -ldebug

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal

clean:
	rm -f $(EE_BIN) $(EE_OBJS)
