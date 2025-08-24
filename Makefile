NAME	=	packer
CC		=	cc
SRCDIR	=	src
OBJDIR	=	obj
T_DIR	=	test_obj
IDIR	=	inc
T_IDIR	=	test_inc
CFLAGS	=	-Wall -Wextra -Werror -I$(IDIR)

SRCS	=	$(SRCDIR)/encryption.c \
			$(SRCDIR)/libft.c \
			$(SRCDIR)/packer.c 
MAIN	=	$(SRCDIR)/main.c

TESTS	=	$(SRCS) \
			$(SRCDIR)/encryption_tests.c \
			$(SRCDIR)/packer_tests.c \
			$(SRCDIR)/main_test.c 

OBJS	=	$(SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%.o) $(MAIN:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
T_OBJS	=	$(TESTS:$(SRCDIR)/%.c=$(T_DIR)/%.o)

RM		=	rm -rf

# Pattern rule for normal objects
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Pattern rule for test objects
$(T_DIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) -DTESTS $(CFLAGS) -I$(T_IDIR) -c $< -o $@

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $(NAME)

test: $(T_OBJS)
	$(CC) -DTESTS $(CFLAGS) -I$(T_IDIR) $^ -o $(NAME)_test
	@./$(NAME)_test && rm -f $(NAME)_test
	@$(RM) $(T_DIR) $(NAME)_test

all: $(NAME)

clean:
	$(RM) $(OBJDIR) $(T_DIR) $(NAME)_test

fclean: clean
	$(RM) $(NAME)

re: fclean all

.PHONY: all clean fclean re test