# Tests natifs : compile la logique + le rendu logiciel avec g++ (aucune dépendance STM32)
CXX      ?= g++
ROOT     := ..
CXXFLAGS := -std=gnu++17 -O2 -Wall -Wextra -Wno-unused-parameter -fno-exceptions -fno-rtti \
            -I$(ROOT)/include -DARCADE_PROFILE=1 -g
SRCS     := host_main.cpp Gfx_host.cpp Platform_host.cpp \
            $(ROOT)/src/arcade/Game.cpp $(ROOT)/src/arcade/Enemies.cpp $(ROOT)/src/arcade/Pong.cpp \
            $(ROOT)/src/arcade/SpaceInvaders.cpp $(ROOT)/src/arcade/Controller.cpp $(ROOT)/src/arcade/View.cpp \
            $(ROOT)/src/gfx/Draw.cpp $(ROOT)/src/gfx/Font8x8.cpp $(ROOT)/src/assets/Sprites.cpp

host_test: $(SRCS) $(wildcard $(ROOT)/include/*/*.hpp)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@

run: host_test
	./host_test --shots

asan: $(SRCS)
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined $(SRCS) -o host_test_asan && ./host_test_asan

clean:
	rm -f host_test host_test_asan *.ppm
