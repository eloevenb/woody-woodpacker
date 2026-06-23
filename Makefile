NAME=woody-woodpacker
CC = gcc

# Detect if MinGW is available for Windows cross-compilation
MINGW_CC = $(shell which x86_64-w64-mingw32-gcc 2>/dev/null || which i686-w64-mingw32-gcc 2>/dev/null || echo "")
MINGW32_CC = $(shell which i686-w64-mingw32-gcc 2>/dev/null || echo "")

# Common flags
INCLUDES = -I$(PWD)/include

# Packer flags (normal program with libc)
LIBARG_PATH = libarg
LIBARG_SRCS = $(LIBARG_PATH)/src/ft_arg_init.c \
              $(LIBARG_PATH)/src/ft_arg_parse.c \
              $(LIBARG_PATH)/src/ft_arg_getters.c \
              $(LIBARG_PATH)/src/ft_arg_free.c \
              $(LIBARG_PATH)/src/ft_arg_help.c \
              $(LIBARG_PATH)/src/ft_arg_internal.c
PACKER_CFLAGS = -Wall -Wextra -Werror -O0 $(INCLUDES) -I.

# Freestanding flags for embedded components (stage1, stage2)
FREESTANDING_CFLAGS = -Wall -Wextra -Werror -O0 -fPIC -ffreestanding -fno-stack-protector \
         -fno-asynchronous-unwind-tables -fomit-frame-pointer \
         -fno-ident -nostdlib -nostartfiles \
         $(INCLUDES)

# Windows flags for MinGW cross-compilation
WIN_CFLAGS = -Wall -Wextra -Werror -O0 -fPIC -nostdlib -nostartfiles \
         -fno-stack-protector -fno-asynchronous-unwind-tables \
         -fomit-frame-pointer -fno-ident \
         -Wno-cast-function-type \
         $(INCLUDES) -DWINDOWS

WIN32_CFLAGS = -Wall -Wextra -Werror -O0 -fPIC -nostdlib -nostartfiles \
         -fno-stack-protector -fno-asynchronous-unwind-tables \
         -fomit-frame-pointer -fno-ident \
         -Wno-cast-function-type \
         $(INCLUDES) -DWINDOWS -DWIN32

# Directories
SRCDIR = src
LIBDIR = lib
INCDIR = include
OBJDIR = obj
BINDIR = bin
PACKERDIR = src/packer

# Library source files for stage1/stage2 (freestanding only)
LIB_SRCS = $(LIBDIR)/string.c \
           $(LIBDIR)/print.c \
           $(LIBDIR)/heap.c \
           $(LIBDIR)/file.c \
           $(LIBDIR)/chacha20.c \
           $(LIBDIR)/manifest.c \
           $(LIBDIR)/loader.c \
           $(LIBDIR)/dynamic.c \
           $(LIBDIR)/launch.S

# Library object files for stage1/stage2 (freestanding)
LIB_OBJS = $(patsubst $(LIBDIR)/%.c,$(OBJDIR)/lib_%.o,$(filter %.c,$(LIB_SRCS))) \
           $(patsubst $(LIBDIR)/%.S,$(OBJDIR)/lib_%.o,$(filter %.S,$(LIB_SRCS)))

# Packer sources (normal C program with libc)
# Refactored into modular components
PACKER_SRCS = $(SRCDIR)/main.c \
              $(SRCDIR)/packer.c \
              $(PACKERDIR)/layout.c \
              $(PACKERDIR)/elf_builder.c \
              $(PACKERDIR)/pe_builder.c \
              $(PACKERDIR)/pe_relocations.c \
              $(PACKERDIR)/writer.c \
              $(PACKERDIR)/manifest_writer.c \
              $(PACKERDIR)/relocations.c \
              $(PACKERDIR)/utils.c \
              $(PACKERDIR)/crypto.c \
              $(PACKERDIR)/chacha20_crypto.c \
              $(PACKERDIR)/format.c \
              $(PACKERDIR)/format_utils.c \
              $(PACKERDIR)/elf_format.c \
              $(PACKERDIR)/pe_format.c
PACKER_OBJS = $(OBJDIR)/packer_main.o \
              $(OBJDIR)/packer_packer.o \
              $(OBJDIR)/packer_mod_layout.o \
              $(OBJDIR)/packer_mod_elf_builder.o \
              $(OBJDIR)/packer_mod_pe_builder.o \
              $(OBJDIR)/packer_mod_pe_relocations.o \
              $(OBJDIR)/packer_mod_writer.o \
              $(OBJDIR)/packer_mod_manifest_writer.o \
              $(OBJDIR)/packer_mod_relocations.o \
              $(OBJDIR)/packer_mod_utils.o \
              $(OBJDIR)/packer_mod_crypto.o \
              $(OBJDIR)/packer_mod_chacha20_crypto.o \
              $(OBJDIR)/packer_mod_format.o \
              $(OBJDIR)/packer_mod_format_utils.o \
              $(OBJDIR)/packer_mod_elf_format.o \
              $(OBJDIR)/packer_mod_pe_format.o

# Library sources needed by packer (compiled with normal libc flags)
PACKER_LIB_SRCS = $(LIBDIR)/string.c \
                  $(LIBDIR)/chacha20.c \
                  $(LIBDIR)/manifest.c \
                  $(LIBDIR)/dynamic.c \
                  $(LIBDIR)/file_libc.c
PACKER_LIB_OBJS = $(patsubst $(LIBDIR)/%.c,$(OBJDIR)/packer_lib_%.o,$(PACKER_LIB_SRCS))

# libarg object files (compiled as part of packer build)
LIBARG_OBJS = $(patsubst $(LIBARG_PATH)/src/%.c,$(OBJDIR)/libarg_%.o,$(LIBARG_SRCS))

# Stage1 sources (PIE shared object)
STAGE1_SRCS = $(SRCDIR)/start.S \
              $(SRCDIR)/stage1.c
STAGE1_OBJS = $(patsubst $(SRCDIR)/%.S,$(OBJDIR)/stage1_%.o,$(patsubst $(SRCDIR)/%.c,$(OBJDIR)/stage1_%.o,$(STAGE1_SRCS)))

# Stage2 sources (PIE executable)
# Note: stage2 doesn't use start.S - it has its own 'entry' function
STAGE2_SRCS = $(SRCDIR)/stage2.c \
                $(SRCDIR)/stage2_crypto.c
STAGE2_OBJS = $(OBJDIR)/stage2_stage2.o \
              $(OBJDIR)/stage2_stage2_crypto.o

# Windows Stage1/Stage2 library sources (cross-compiled with MinGW)
# Main entry points are in src/stage1_win.c and src/stage2_win.c
# Helper functions are in lib/
WIN_STAGE1_SRCS = $(SRCDIR)/stage1_win.c \
                  $(LIBDIR)/stage1_win_utils.c \
                  $(LIBDIR)/stage1_win_api.c \
                  $(LIBDIR)/stage1_win_manifest.c \
                  $(LIBDIR)/stage1_win_pe.c

WIN_STAGE2_SRCS = $(SRCDIR)/stage2_win.c \
                  $(LIBDIR)/stage2_win_utils.c \
                  $(LIBDIR)/stage2_win_api.c \
                  $(LIBDIR)/stage2_win_decrypt.c \
                  $(LIBDIR)/stage2_win_pe.c \
                  $(LIBDIR)/stage2_win_manifest.c

# Windows library sources (minimal versions for Windows)
WIN_LIB_SRCS = $(LIBDIR)/string.c \
               $(LIBDIR)/chacha20.c

# Targets
TARGETS = $(BINDIR)/$(NAME) $(BINDIR)/stage1 $(BINDIR)/stage2

# Windows targets (if MinGW is available)
ifneq ($(MINGW_CC),)
TARGETS += $(BINDIR)/stage1_win.exe $(BINDIR)/stage2_win.dll
endif

# Windows 32-bit targets (if 32-bit MinGW is available)
ifneq ($(MINGW32_CC),)
TARGETS += $(BINDIR)/stage1_win32.exe $(BINDIR)/stage2_win32.dll
endif


all: $(OBJDIR) $(BINDIR) $(TARGETS)
	@echo "Build complete"

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(BINDIR):
	mkdir -p $(BINDIR)

# Library objects for packer (normal compilation with libc)
$(OBJDIR)/packer_lib_%.o: $(LIBDIR)/%.c
	$(CC) $(PACKER_CFLAGS) -c $< -o $@

# libarg object files
$(OBJDIR)/libarg_%.o: $(LIBARG_PATH)/src/%.c
	$(CC) $(PACKER_CFLAGS) -c $< -o $@

# Library objects for stage1/stage2 (freestanding)
$(OBJDIR)/lib_%.o: $(LIBDIR)/%.c
	$(CC) $(FREESTANDING_CFLAGS) -c $< -o $@

$(OBJDIR)/lib_%.o: $(LIBDIR)/%.S
	$(CC) $(FREESTANDING_CFLAGS) -c $< -o $@

# Packer object files from src/
$(OBJDIR)/packer_%.o: $(SRCDIR)/%.c
	$(CC) $(PACKER_CFLAGS) -c $< -o $@

# Packer object files from src/packer/ - use packer_mod_ prefix
$(OBJDIR)/packer_mod_%.o: $(PACKERDIR)/%.c
	$(CC) $(PACKER_CFLAGS) -c $< -o $@

# Stage1 objects (PIE shared object, freestanding)
$(OBJDIR)/stage1_%.o: $(SRCDIR)/%.S
	$(CC) $(FREESTANDING_CFLAGS) -DSTAGE1 -c $< -o $@

$(OBJDIR)/stage1_%.o: $(SRCDIR)/%.c
	$(CC) $(FREESTANDING_CFLAGS) -DSTAGE1 -c $< -o $@

# Stage2 objects (PIE shared object, freestanding)
$(OBJDIR)/stage2_%.o: $(SRCDIR)/%.S
	$(CC) $(FREESTANDING_CFLAGS) -DSTAGE2 -c $< -o $@

$(OBJDIR)/stage2_%.o: $(SRCDIR)/%.c
	$(CC) $(FREESTANDING_CFLAGS) -DSTAGE2 -c $< -o $@

# Final binaries

# packer - normal program with libc, links against packer_lib_*.o and libarg
$(BINDIR)/$(NAME): $(PACKER_OBJS) $(PACKER_LIB_OBJS) $(LIBARG_OBJS)
	$(CC) $(PACKER_CFLAGS) -o $@ $^
	@echo "Built $(NAME)"
	@file $@

# stage1 - PIE executable (ET_DYN), freestanding
$(BINDIR)/stage1: $(STAGE1_OBJS) $(LIB_OBJS)
	$(CC) -pie -fPIE -nostdlib -o $@ $^ -Wl,-z,norelro
	@echo "Built stage1 (PIE executable)"
	@file $@

# stage2 - PIE executable (ET_DYN), freestanding
$(BINDIR)/stage2: $(STAGE2_OBJS) $(LIB_OBJS)
	$(CC) -pie -fPIE -nostdlib -o $@ $^ -Wl,-z,norelro
	@echo "Built stage2 (PIE executable)"
	@file $@

# ============================================================================
# Windows Cross-Compilation Targets (MinGW)
# ============================================================================

# Windows object directories
WIN_OBJDIR = $(OBJDIR)/win
WIN32_OBJDIR = $(OBJDIR)/win32

$(WIN_OBJDIR):
	mkdir -p $(WIN_OBJDIR)

$(WIN32_OBJDIR):
	mkdir -p $(WIN32_OBJDIR)

# Windows stage1 (64-bit PE executable) object files
$(WIN_OBJDIR)/start_win.o: $(SRCDIR)/start_win.S | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/stage1_win.o: $(SRCDIR)/stage1_win.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/stage1_win_%.o: $(LIBDIR)/stage1_win_%.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/chacha20.o: $(LIBDIR)/chacha20.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -c $< -o $@

# All stage1_win object files
WIN_STAGE1_OBJS = $(WIN_OBJDIR)/start_win.o \
                  $(WIN_OBJDIR)/stage1_win.o \
                  $(WIN_OBJDIR)/stage1_win_utils.o \
                  $(WIN_OBJDIR)/stage1_win_api.o \
                  $(WIN_OBJDIR)/stage1_win_manifest.o \
                  $(WIN_OBJDIR)/stage1_win_pe.o \
                  $(WIN_OBJDIR)/chacha20.o

$(BINDIR)/stage1_win.exe: $(WIN_STAGE1_OBJS)
	$(MINGW_CC) -o $@ $^ -nostartfiles -nostdlib -mconsole -Wl,--subsystem,console,-eentry
	@echo "Built stage1_win.exe (Windows 64-bit loader)"
	@file $@ || echo "file command not available"

# Windows stage2 (64-bit PE DLL) object files
$(WIN_OBJDIR)/stage2_win.o: $(SRCDIR)/stage2_win.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN_OBJDIR)/stage2_win_%.o: $(LIBDIR)/stage2_win_%.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE2 -c $< -o $@

# All stage2_win object files
WIN_STAGE2_OBJS = $(WIN_OBJDIR)/stage2_win.o \
                  $(WIN_OBJDIR)/stage2_win_utils.o \
                  $(WIN_OBJDIR)/stage2_win_api.o \
                  $(WIN_OBJDIR)/stage2_win_decrypt.o \
                  $(WIN_OBJDIR)/stage2_win_pe.o \
                  $(WIN_OBJDIR)/stage2_win_manifest.o \
                  $(WIN_OBJDIR)/chacha20.o

$(BINDIR)/stage2_win.dll: $(WIN_STAGE2_OBJS)
	$(MINGW_CC) -shared -o $@ $^ -nostartfiles -nostdlib -Wl,--subsystem,console,-estage2_entry
	@echo "Built stage2_win.dll (Windows 64-bit stage2)"
	@file $@ || echo "file command not available"

# Windows stage1/2 (32-bit) build rules
ifneq ($(MINGW32_CC),)

$(WIN32_OBJDIR)/start_win.o: $(SRCDIR)/start_win.S | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/stage1_win32.o: $(SRCDIR)/stage1_win.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/stage1_win_%.o: $(LIBDIR)/stage1_win_%.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/chacha20.o: $(LIBDIR)/chacha20.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -c $< -o $@

# 32-bit stage1_win object files
WIN32_STAGE1_OBJS = $(WIN32_OBJDIR)/start_win.o \
                    $(WIN32_OBJDIR)/stage1_win32.o \
                    $(WIN32_OBJDIR)/stage1_win_utils.o \
                    $(WIN32_OBJDIR)/stage1_win_api.o \
                    $(WIN32_OBJDIR)/stage1_win_manifest.o \
                    $(WIN32_OBJDIR)/stage1_win_pe.o \
                    $(WIN32_OBJDIR)/chacha20.o

$(BINDIR)/stage1_win32.exe: $(WIN32_STAGE1_OBJS)
	$(MINGW32_CC) -o $@ $^ -nostartfiles -nostdlib -mconsole -Wl,--subsystem,console,-e_entry
	@echo "Built stage1_win32.exe (Windows 32-bit loader)"

$(WIN32_OBJDIR)/stage2_win32.o: $(SRCDIR)/stage2_win.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN32_OBJDIR)/stage2_win_%.o: $(LIBDIR)/stage2_win_%.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE2 -c $< -o $@

# 32-bit stage2_win object files
WIN32_STAGE2_OBJS = $(WIN32_OBJDIR)/stage2_win32.o \
                    $(WIN32_OBJDIR)/stage2_win_utils.o \
                    $(WIN32_OBJDIR)/stage2_win_api.o \
                    $(WIN32_OBJDIR)/stage2_win_decrypt.o \
                    $(WIN32_OBJDIR)/stage2_win_pe.o \
                    $(WIN32_OBJDIR)/stage2_win_manifest.o \
                    $(WIN32_OBJDIR)/chacha20.o

$(BINDIR)/stage2_win32.dll: $(WIN32_STAGE2_OBJS)
	$(MINGW32_CC) -shared -o $@ $^ -nostartfiles -nostdlib -Wl,--subsystem,console,-e_stage2_entry
	@echo "Built stage2_win32.dll (Windows 32-bit stage2)"
endif

clean:
	rm -rf $(OBJDIR)

fclean: clean
	rm -rf $(BINDIR)

re: fclean all

.PHONY: all clean fclean re
