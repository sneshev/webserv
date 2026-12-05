NAME = webserv
 
FLAGS = -Wall -Wextra -Werror -g3 -O0 -MMD -MP -std=c++17 -DPROJECT_DIR=\"$(CURDIR)\"

SRCS = $(wildcard src/*.cpp)
OBJS = $(SRCS:src/%.cpp=obj/%.o)
DEPS = $(OBJS:.o=.d)


all: $(NAME)


$(NAME): $(OBJS)
	c++ $(FLAGS) $(OBJS) -o $(NAME)

obj/%.o: src/%.cpp | obj
	c++ $(FLAGS) -I inc -c $< -o $@

obj:
	@mkdir -p obj


clean:
	rm -rf obj

fclean: clean
	rm -rf $(NAME)

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re