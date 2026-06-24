NAME=woody-woodpacker
CC = gcc

# Detect if MinGW is available for Windows cross-compilation
MINGW_CC = $(shell which x86_64-w64-mingw32-gcc 2>/dev/null || which i686-w64-mingw32-gcc 2>/dev/null || echo "")
MINGW32_CC = $(shell which i686-w64-mingw32-gcc 2>/dev/null || echo "")

# libft configuration
LIBFT_PATH = libft
LIBFT = $(LIBFT_PATH)/libft.a
LIBFT_FREE = $(LIBFT_PATH)/libft_freestanding.a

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
PACKER_CFLAGS = -Wall -Wextra -Werror -O0 $(INCLUDES) -I. -I$(LIBFT_PATH)

# Freestanding flags for embedded components (stage1, stage2)
FREESTANDING_CFLAGS = -Wall -Wextra -Werror -O0 -fPIC -ffreestanding -fno-stack-protector \
         -fno-asynchronous-unwind-tables -fomit-frame-pointer \
         -fno-ident -nostdlib -nostartfiles -DFREESTANDING \
         $(INCLUDES) -I$(LIBFT_PATH)

# Windows flags for MinGW cross-compilation
WIN_CFLAGS = -Wall -Wextra -Werror -O0 -fPIC -nostdlib -nostartfiles \
         -fno-stack-protector -fno-asynchronous-unwind-tables \
         -fomit-frame-pointer -fno-ident \
         -Wno-cast-function-type \
         $(INCLUDES) -DWINDOWS -DFREESTANDING

WIN32_CFLAGS = -Wall -Wextra -Werror -O0 -fPIC -nostdlib -nostartfiles \
         -fno-stack-protector -fno-asynchronous-unwind-tables \
         -fomit-frame-pointer -fno-ident \
         -Wno-cast-function-type \
         $(INCLUDES) -DWINDOWS -DWIN32 -DFREESTANDING

# Directories
SRCDIR = src
LIBDIR = lib
INCDIR = include
OBJDIR = obj
BINDIR = bin
PACKERDIR = src/packer

# Library source files for stage1/stage2 (freestanding only)
# Note: string/memory functions now come from libft_freestanding.a
# Note: I/O functions (ft_puts, ft_putchar, etc.) now come from libft_freestanding.a
LIB_SRCS = $(LIBDIR)/heap.c \
           $(LIBDIR)/file.c \
           $(LIBDIR)/chacha20.c \
           $(LIBDIR)/manifest.c \
           $(LIBDIR)/loader.c \
           $(LIBDIR)/dynamic.c \
           $(LIBDIR)/elf_utils.c \
           $(LIBDIR)/rela.c \
           $(LIBDIR)/syscall.c \
           $(LIBDIR)/launch.S

# Library object files for stage1/stage2 (freestanding)
LIB_OBJS = $(patsubst $(LIBDIR)/%.c,$(OBJDIR)/lib_%.o,$(filter %.c,$(LIB_SRCS))) \
           $(patsubst $(LIBDIR)/%.S,$(OBJDIR)/lib_%.o,$(filter %.S,$(LIB_SRCS)))

# Packer sources (normal C program with libc)
# Refactored into modular components in src/packer/
PACKER_SRCS = $(SRCDIR)/main.c \
              $(SRCDIR)/packer.c \
              $(SRCDIR)/args.c \
              $(SRCDIR)/elf/elf_output.c \
              $(SRCDIR)/elf/elf_manifest_writer.c \
              $(SRCDIR)/pe/pe_output.c \
              $(SRCDIR)/pe/pe_manifest_writer.c \
              $(PACKERDIR)/layout.c \
              $(SRCDIR)/elf/elf_builder.c \
              $(SRCDIR)/pe/pe_builder.c \
              $(SRCDIR)/elf/elf_relocations.c \
              $(PACKERDIR)/utils.c \
              $(PACKERDIR)/crypto.c \
              $(PACKERDIR)/format.c \
              $(PACKERDIR)/format_utils.c \
              $(SRCDIR)/elf/elf_format.c \
              $(SRCDIR)/pe/pe_format.c \
              $(SRCDIR)/pe/pe_stage_2_writer.c \
              $(SRCDIR)/pe/pe_guest_writer.c \
              $(PACKERDIR)/validate.c \
              $(PACKERDIR)/loader.c \
              $(PACKERDIR)/orchestrator.c \
              $(PACKERDIR)/writer.c \
              $(PACKERDIR)/output.c \
              $(PACKERDIR)/cleanup.c \
              $(PACKERDIR)/check.c

PACKER_OBJS = $(patsubst %.c,$(OBJDIR)/%.o,$(PACKER_SRCS))

# Library sources needed by packer (compiled with normal libc flags)
# Note: lib/string.c is replaced by libft.a which provides standard string functions
PACKER_LIB_SRCS = $(LIBDIR)/heap.c \
                  $(LIBDIR)/chacha20.c \
                  $(LIBDIR)/manifest.c \
                  $(LIBDIR)/dynamic.c \
                  $(LIBDIR)/elf_utils.c \
                  $(LIBDIR)/rela.c \
                  $(LIBDIR)/syscall.c \
                  $(LIBDIR)/file_libc.c \
                  $(LIBDIR)/packer_utils.c \
                  $(LIBDIR)/io.c \
                  $(LIBDIR)/pe_utils_libc.c
PACKER_LIB_OBJS = $(patsubst $(LIBDIR)/%.c,$(OBJDIR)/packer_lib_%.o,$(PACKER_LIB_SRCS))

# libarg object files (compiled as part of packer build)
LIBARG_OBJS = $(patsubst $(LIBARG_PATH)/src/%.c,$(OBJDIR)/libarg_%.o,$(LIBARG_SRCS))

# Stage1 sources (PIE shared object)
STAGE1_SRCS = $(SRCDIR)/elf/start_elf.S \
              $(SRCDIR)/elf/stage1_elf.c
STAGE1_OBJS = $(patsubst $(SRCDIR)/%.S,$(OBJDIR)/stage1_%.o,$(patsubst $(SRCDIR)/%.c,$(OBJDIR)/stage1_%.o,$(STAGE1_SRCS)))

# Stage2 sources (PIE executable)
# Note: stage2 doesn't use elf/start_elf.S - it has its own 'entry' function
STAGE2_SRCS = $(SRCDIR)/elf/stage2_elf.c
STAGE2_OBJS = $(OBJDIR)/stage2_elf/stage2_elf.o

# Windows Stage1/Stage2 library sources (cross-compiled with MinGW)
# Main entry points are in src/pe/stage1_pe.c and src/pe/stage2_pe.c
# Helper functions are in lib/pe_*.c (consolidated from stage1_win_* and stage2_win_*)
WIN_STAGE1_SRCS = $(SRCDIR)/pe/stage1_pe.c \
                  $(LIBDIR)/pe/pe_api.c \
                  $(LIBDIR)/pe/pe_utils.c \
                  $(LIBDIR)/pe/pe_hash.c \
                  $(LIBDIR)/pe/pe_loader.c \
                  $(LIBDIR)/pe/pe_manifest.c

WIN_STAGE2_SRCS = $(SRCDIR)/pe/stage2_pe.c \
                  $(LIBDIR)/pe/pe_api.c \
                  $(LIBDIR)/pe/pe_utils.c \
                  $(LIBDIR)/pe/pe_hash.c \
                  $(LIBDIR)/pe/pe_guest.c \
                  $(LIBDIR)/pe/pe_decrypt.c \
                  $(LIBDIR)/pe/pe_manifest_mem.c

# Windows library sources (minimal versions for Windows)
WIN_LIB_SRCS = $(LIBDIR)/chacha20.c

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
$(OBJDIR)/packer_lib_%.o: $(LIBDIR)/%.c $(LIBFT)
	$(CC) $(PACKER_CFLAGS) -c $< -o $@

# libarg object files
$(OBJDIR)/libarg_%.o: $(LIBARG_PATH)/src/%.c $(LIBFT)
	$(CC) $(PACKER_CFLAGS) -c $< -o $@

# Library objects for stage1/stage2 (freestanding)
$(OBJDIR)/lib_%.o: $(LIBDIR)/%.c
	$(CC) $(FREESTANDING_CFLAGS) -c $< -o $@

$(OBJDIR)/lib_%.o: $(LIBDIR)/%.S
	$(CC) $(FREESTANDING_CFLAGS) -c $< -o $@

# no-libc objects (freestanding, no libc dependency)
$(OBJDIR)/lib_no-libc/%.o: $(LIBDIR)/no-libc/%.c
	@mkdir -p $(OBJDIR)/lib_no-libc
	$(CC) $(FREESTANDING_CFLAGS) -c $< -o $@

# Packer object files - preserve directory structure in OBJDIR
$(OBJDIR)/%.o: %.c $(LIBFT)
	@mkdir -p $(dir $@)
	$(CC) $(PACKER_CFLAGS) -c $< -o $@

# Stage1 objects (PIE shared object, freestanding)
$(OBJDIR)/stage1_%.o: $(SRCDIR)/%.S
	@mkdir -p $(@D)
	$(CC) $(FREESTANDING_CFLAGS) -DSTAGE1 -c $< -o $@

$(OBJDIR)/stage1_%.o: $(SRCDIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(FREESTANDING_CFLAGS) -DSTAGE1 -c $< -o $@

# Stage2 objects (PIE shared object, freestanding)
$(OBJDIR)/stage2_%.o: $(SRCDIR)/%.S
	@mkdir -p $(@D)
	$(CC) $(FREESTANDING_CFLAGS) -DSTAGE2 -c $< -o $@

$(OBJDIR)/stage2_%.o: $(SRCDIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(FREESTANDING_CFLAGS) -DSTAGE2 -c $< -o $@

# Final binaries

# libft static library
$(LIBFT):
	$(MAKE) -C $(LIBFT_PATH)
	@echo "Built libft.a"

# packer - normal program with libc, links against packer_lib_*.o, libarg, and libft
$(BINDIR)/$(NAME): $(PACKER_OBJS) $(PACKER_LIB_OBJS) $(LIBARG_OBJS) $(LIBFT)
	$(CC) $(PACKER_CFLAGS) -o $@ $^ $(LIBFT)
	@echo "Built $(NAME)"
	@file $@

# libft freestanding library
$(LIBFT_FREE):
	$(MAKE) -C $(LIBFT_PATH) all_freestanding

# stage1 - PIE executable (ET_DYN), freestanding
$(BINDIR)/stage1: $(STAGE1_OBJS) $(LIB_OBJS) $(LIBFT_FREE)
	$(CC) -pie -fPIE -nostdlib -o $@ $(STAGE1_OBJS) $(LIB_OBJS) $(LIBFT_FREE) -Wl,-z,norelro
	@echo "Built stage1 (PIE executable)"
	@file $@

# stage2 - PIE executable (ET_DYN), freestanding
$(BINDIR)/stage2: $(STAGE2_OBJS) $(LIB_OBJS) $(LIBFT_FREE)
	$(CC) -pie -fPIE -nostdlib -o $@ $(STAGE2_OBJS) $(LIB_OBJS) $(LIBFT_FREE) -Wl,-z,norelro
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
$(WIN_OBJDIR)/start_win.o: $(SRCDIR)/pe/start_pe.S | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/stage1_win.o: $(SRCDIR)/pe/stage1_pe.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/pe_%.o: $(LIBDIR)/pe/pe_%.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -c $< -o $@

$(WIN_OBJDIR)/pe_api_stage1.o: $(LIBDIR)/pe/pe_api.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/pe_utils_stage1.o: $(LIBDIR)/pe/pe_utils.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/pe_hash.o: $(LIBDIR)/pe/pe_hash.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -c $< -o $@

$(WIN_OBJDIR)/pe_loader.o: $(LIBDIR)/pe/pe_loader.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/pe_manifest.o: $(LIBDIR)/pe/pe_manifest.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN_OBJDIR)/chacha20.o: $(LIBDIR)/chacha20.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -c $< -o $@

# All stage1_win object files
WIN_STAGE1_OBJS = $(WIN_OBJDIR)/start_win.o \
                  $(WIN_OBJDIR)/stage1_win.o \
                  $(WIN_OBJDIR)/pe_api_stage1.o \
                  $(WIN_OBJDIR)/pe_utils_stage1.o \
                  $(WIN_OBJDIR)/pe_hash.o \
                  $(WIN_OBJDIR)/pe_loader.o \
                  $(WIN_OBJDIR)/pe_manifest.o \
                  $(WIN_OBJDIR)/chacha20.o

$(BINDIR)/stage1_win.exe: $(WIN_STAGE1_OBJS)
	$(MINGW_CC) -o $@ $^ -nostartfiles -nostdlib -mconsole -Wl,--subsystem,console,-eentry
	@echo "Built stage1_win.exe (Windows 64-bit loader)"
	@file $@ || echo "file command not available"

# Windows stage2 (64-bit PE DLL) object files
$(WIN_OBJDIR)/stage2_win.o: $(SRCDIR)/pe/stage2_pe.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN_OBJDIR)/pe_api_stage2.o: $(LIBDIR)/pe/pe_api.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN_OBJDIR)/pe_utils_stage2.o: $(LIBDIR)/pe/pe_utils.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN_OBJDIR)/pe_guest.o: $(LIBDIR)/pe/pe_guest.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN_OBJDIR)/pe_decrypt.o: $(LIBDIR)/pe/pe_decrypt.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN_OBJDIR)/pe_manifest_mem.o: $(LIBDIR)/pe/pe_manifest_mem.c | $(WIN_OBJDIR)
	$(MINGW_CC) $(WIN_CFLAGS) -DSTAGE2 -c $< -o $@

# All stage2_win object files
WIN_STAGE2_OBJS = $(WIN_OBJDIR)/stage2_win.o \
                  $(WIN_OBJDIR)/pe_api_stage2.o \
                  $(WIN_OBJDIR)/pe_utils_stage2.o \
                  $(WIN_OBJDIR)/pe_hash.o \
                  $(WIN_OBJDIR)/pe_guest.o \
                  $(WIN_OBJDIR)/pe_decrypt.o \
                  $(WIN_OBJDIR)/pe_manifest_mem.o \
                  $(WIN_OBJDIR)/chacha20.o

$(BINDIR)/stage2_win.dll: $(WIN_STAGE2_OBJS)
	$(MINGW_CC) -shared -o $@ $^ -nostartfiles -nostdlib -Wl,--subsystem,console,-estage2_entry
	@echo "Built stage2_win.dll (Windows 64-bit stage2)"
	@file $@ || echo "file command not available"

# Windows stage1/2 (32-bit) build rules
ifneq ($(MINGW32_CC),)

$(WIN32_OBJDIR)/start_win.o: $(SRCDIR)/pe/start_pe.S | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/stage1_win32.o: $(SRCDIR)/pe/stage1_pe.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/pe_api_stage1.o: $(LIBDIR)/pe/pe_api.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/pe_utils_stage1.o: $(LIBDIR)/pe/pe_utils.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/pe_hash.o: $(LIBDIR)/pe/pe_hash.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -c $< -o $@

$(WIN32_OBJDIR)/pe_loader.o: $(LIBDIR)/pe/pe_loader.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/pe_manifest.o: $(LIBDIR)/pe/pe_manifest.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE1 -c $< -o $@

$(WIN32_OBJDIR)/chacha20.o: $(LIBDIR)/chacha20.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -c $< -o $@

# 32-bit stage1_win object files
WIN32_STAGE1_OBJS = $(WIN32_OBJDIR)/start_win.o \
                    $(WIN32_OBJDIR)/stage1_win32.o \
                    $(WIN32_OBJDIR)/pe_api_stage1.o \
                    $(WIN32_OBJDIR)/pe_utils_stage1.o \
                    $(WIN32_OBJDIR)/pe_hash.o \
                    $(WIN32_OBJDIR)/pe_loader.o \
                    $(WIN32_OBJDIR)/pe_manifest.o \
                    $(WIN32_OBJDIR)/chacha20.o

$(BINDIR)/stage1_win32.exe: $(WIN32_STAGE1_OBJS)
	$(MINGW32_CC) -o $@ $^ -nostartfiles -nostdlib -mconsole -Wl,--subsystem,console,-e_entry
	@echo "Built stage1_win32.exe (Windows 32-bit loader)"

$(WIN32_OBJDIR)/stage2_win32.o: $(SRCDIR)/pe/stage2_pe.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN32_OBJDIR)/pe_api_stage2.o: $(LIBDIR)/pe/pe_api.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN32_OBJDIR)/pe_utils_stage2.o: $(LIBDIR)/pe/pe_utils.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN32_OBJDIR)/pe_guest.o: $(LIBDIR)/pe/pe_guest.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN32_OBJDIR)/pe_decrypt.o: $(LIBDIR)/pe/pe_decrypt.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE2 -c $< -o $@

$(WIN32_OBJDIR)/pe_manifest_mem.o: $(LIBDIR)/pe/pe_manifest_mem.c | $(WIN32_OBJDIR)
	$(MINGW32_CC) $(WIN32_CFLAGS) -DSTAGE2 -c $< -o $@

# 32-bit stage2_win object files
WIN32_STAGE2_OBJS = $(WIN32_OBJDIR)/stage2_win32.o \
                    $(WIN32_OBJDIR)/pe_api_stage2.o \
                    $(WIN32_OBJDIR)/pe_utils_stage2.o \
                    $(WIN32_OBJDIR)/pe_hash.o \
                    $(WIN32_OBJDIR)/pe_guest.o \
                    $(WIN32_OBJDIR)/pe_decrypt.o \
                    $(WIN32_OBJDIR)/pe_manifest_mem.o \
                    $(WIN32_OBJDIR)/chacha20.o

$(BINDIR)/stage2_win32.dll: $(WIN32_STAGE2_OBJS)
	$(MINGW32_CC) -shared -o $@ $^ -nostartfiles -nostdlib -Wl,--subsystem,console,-e_stage2_entry
	@echo "Built stage2_win32.dll (Windows 32-bit stage2)"
endif

clean:
	rm -rf $(OBJDIR)
	$(MAKE) -C $(LIBFT_PATH) clean

fclean: clean
	rm -rf $(BINDIR)
	$(MAKE) -C $(LIBFT_PATH) fclean

re: fclean all

re: fclean all

.PHONY: all clean fclean re
