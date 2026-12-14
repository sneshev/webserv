NAME = webserv

CXX = c++
FLAGS = -Wall -Wextra -Werror -std=c++17 -g -MMD -MP -DPROJECT_DIR=\"$(CURDIR)\"
INCLUDES = -Iinc -Iinc/utils -Iinc/config -Iinc/http -Iinc/networking

SRCS =	$(wildcard src/*.cpp) \
		$(wildcard src/http/*.cpp) \
		$(wildcard src/utils/*.cpp) \
		$(wildcard src/config/*.cpp) \
		$(wildcard src/networking/*.cpp)

OBJS = $(patsubst src/%.cpp,obj/%.o,$(SRCS))
DEPS = $(OBJS:.o=.d)


all: $(NAME)


$(NAME): $(OBJS)
	$(CXX) $(FLAGS) $(OBJS) -o $(NAME)

obj/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf obj

fclean: clean
	rm -rf $(NAME)

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re