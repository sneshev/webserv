NAME = webserv
 
FLAGS = -Wall -Wextra -Werror -g3 -O0 -MMD -MP -std=c++17 -DPROJECT_DIR=\"$(CURDIR)\"

SRCS = $(shell find src -type f -name '*.cpp')
OBJS = $(patsubst src/%.cpp,obj/%.o,$(SRCS))
DEPS = $(OBJS:.o=.d)


all: $(NAME)


$(NAME): $(OBJS)
	c++ $(FLAGS) $(OBJS) -o $(NAME)

obj/%.o: src/%.cpp | obj
	@mkdir -p $(dir $@)
	c++ $(FLAGS) -Iinc -Iinc/utils -Iinc/config -c $< -o $@

obj:
	@mkdir -p obj


clean:
	rm -rf obj

fclean: clean
	rm -rf $(NAME)

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re