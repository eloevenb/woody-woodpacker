NAME	=	packer
CC		=	cc
SRCDIR	=	src
OBJDIR	=	obj
SRCS	=	main.c parse_headers.c encryption.c segment.c write_payload.c
OBJS	=	$(addprefix $(OBJDIR)/, $(SRCS:%.c=%.o))
RM		=	rm -rf
IDIR	=	inc
CFLAGS	=	-Wall -Wextra -Werror -I$(IDIR)

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(NAME):	$(OBJS)
	$(CC) $(CFLAGS) $^ -o $(NAME)

all:		$(NAME)

clean:
	$(RM) $(OBJDIR)

fclean:		clean
	$(RM) $(NAME)

re:			fclean all

.PHONY:		all clean fclean re