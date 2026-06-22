NAME=woody-woodpacker
CC = gcc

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
              $(PACKERDIR)/writer.c \
              $(PACKERDIR)/manifest_writer.c \
              $(PACKERDIR)/relocations.c \
              $(PACKERDIR)/utils.c \
              $(PACKERDIR)/crypto.c \
              $(PACKERDIR)/chacha20_crypto.c
PACKER_OBJS = $(OBJDIR)/packer_main.o \
              $(OBJDIR)/packer_packer.o \
              $(OBJDIR)/packer_mod_layout.o \
              $(OBJDIR)/packer_mod_elf_builder.o \
              $(OBJDIR)/packer_mod_writer.o \
              $(OBJDIR)/packer_mod_manifest_writer.o \
              $(OBJDIR)/packer_mod_relocations.o \
              $(OBJDIR)/packer_mod_utils.o \
              $(OBJDIR)/packer_mod_crypto.o \
              $(OBJDIR)/packer_mod_chacha20_crypto.o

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

# Targets
TARGETS = $(BINDIR)/$(NAME) $(BINDIR)/stage1 $(BINDIR)/stage2

.PHONY: all clean fclean re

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


clean:
	rm -rf $(OBJDIR)

fclean: clean
	rm -rf $(BINDIR)

re: fclean all

.PHONY: all clean fclean re
