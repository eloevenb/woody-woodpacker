# ============================================================================
# LIBFT Makefile - Standard and Freestanding Builds
# ============================================================================

CC = gcc
RM = rm -f

# Directories
SRCDIR = src
OBJDIR = obj

# Standard build flags
CFLAGS = -Wall -Wextra -Werror

# Freestanding build flags (no libc dependencies at all)
FREESTANDING_CFLAGS = -Wall -Wextra -Werror -O0 -fPIC -ffreestanding \
                      -fno-stack-protector -fno-asynchronous-unwind-tables \
                      -fomit-frame-pointer -fno-ident -nostdlib -nostartfiles

# ============================================================================
# STANDARD BUILD (requires libc)
# ============================================================================

# All standard functions (including those that need malloc/stdio)
FUNC_STD = isalpha isdigit isalnum isascii isprint strlen memset \
           bzero memcpy memmove strlcpy strlcat toupper tolower \
           strchr strrchr strcmp strcpy strncpy strcat strncmp memchr \
           memcmp strnstr strtoul atoi calloc strdup substr strtrim split \
           strjoin itoa strmapi striteri putchar_fd putstr_fd putendl_fd \
           putnbr_fd lstnew lstadd_front lstsize lstlast lstadd_back \
           lstdelone lstclear lstiter lstmap printf utoa strtol strtod realloc

SRC_STD = $(addprefix $(SRCDIR)/, $(addsuffix .c, $(addprefix ft_, $(FUNC_STD))))
OBJS_STD = $(SRC_STD:.c=.o)

NAME = libft.a

# ============================================================================
# FREESTANDING BUILD (no libc - pure functions only)
# ============================================================================

# Pure functions that don't need malloc or I/O
FUNC_FREE = isalpha isdigit isalnum isascii isprint strlen memset \
            bzero memcpy memmove strlcpy strlcat toupper tolower \
            strchr strrchr strcmp strcpy strncpy strcat strncmp memchr \
            memcmp strnstr strtoul atoi striteri

# Freestanding I/O functions (syscalls only, no libc)
FUNC_FREE_IO = freestanding_io

SRC_FREE = $(addprefix $(SRCDIR)/, $(addsuffix .c, $(addprefix ft_, $(FUNC_FREE))))
SRC_FREE_IO = $(addprefix $(SRCDIR)/, $(addsuffix .c, $(addprefix ft_, $(FUNC_FREE_IO))))
OBJS_FREE = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(SRC_FREE) $(SRC_FREE_IO))

NAME_FREE = libft_freestanding.a

# ============================================================================
# TARGETS
# ============================================================================

all: all_std

all_std: $(NAME)

all_freestanding: $(NAME_FREE)

# Standard build
$(SRCDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(NAME): $(OBJS_STD)
	ar -rcs $(NAME) $^
	@echo "Built $(NAME) (standard, with libc)"

# Freestanding build - pure functions only
$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	@mkdir -p $(dir $@)
	$(CC) $(FREESTANDING_CFLAGS) -DUSE_FREESTANDING -c $< -o $@

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(NAME_FREE): $(OBJS_FREE)
	ar -rcs $(NAME_FREE) $^
	@echo "Built $(NAME_FREE) (freestanding, no libc)"

# ============================================================================
# CLEAN
# ============================================================================

clean:
	$(RM) $(OBJS_STD) $(OBJS_FREE)
	$(RM) -rf $(OBJDIR)

fclean: clean
	$(RM) $(NAME) $(NAME_FREE)

re: fclean all

re_freestanding: fclean all_freestanding

.PHONY: all all_std all_freestanding clean fclean re re_freestanding
