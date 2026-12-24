NAME = webserv
 
FLAGS = -Wall -Wextra -Werror -g3 -O0 -MMD -MP -std=c++17 -DPROJECT_DIR=\"$(CURDIR)\"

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

TESTNAME = test_webserv

TESTSRCS =	$(wildcard tests/*.cpp) \
			src/Router.cpp \
			$(wildcard src/http/*.cpp) \
			$(wildcard src/utils/*.cpp) \
			$(wildcard src/config/*.cpp)
TESTOBJS = $(patsubst tests/%.cpp,obj/test/%.o,$(filter tests/%.cpp,$(TESTSRCS))) \
		   $(patsubst src/%.cpp,obj/test/%.o,$(filter src/%.cpp,$(TESTSRCS)))
TESTDEPS = $(TESTOBJS:.o=.d)


all: $(NAME)


$(NAME): $(OBJS)
	$(CXX) $(FLAGS) $(OBJS) -o $(NAME)

obj/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) $(INCLUDES) -c $< -o $@

test: $(TESTNAME)

$(TESTNAME): $(TESTOBJS)
	$(CXX) $(FLAGS) $(TESTOBJS) -o $(TESTNAME)

obj/test/%.o: tests/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) $(INCLUDES) -c $< -o $@

obj/test/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf obj

clean_test:
	rm -rf obj/test

fclean: clean
	rm -rf $(NAME) $(TESTNAME)

fclean_test: clean_test
	rm -rf $(TESTNAME)

re: fclean all

re_test: fclean_test test

-include $(DEPS) $(TESTDEPS)

.PHONY: all clean fclean re test re_test clean_test fclean_test