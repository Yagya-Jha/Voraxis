CXX      ?= g++
CC       ?= gcc
ARCH     ?= -march=native
LTO      ?= -flto=auto

COMMON_WARN := -Wall -Wextra -Isrc/syzygy
BASE_CXXFLAGS := -std=c++17 $(COMMON_WARN)
BASE_CFLAGS   := $(COMMON_WARN)
LDFLAGS       := -lpthread

BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
TARGET    ?= $(BUILD_DIR)/voraxis

CPP_SRCS := src/board.cpp src/movegen.cpp src/magic.cpp src/search.cpp \
            src/threadpool.cpp src/evaluate.cpp src/uci.cpp src/see.cpp \
            src/book.cpp src/syzygy_bridge.cpp
MAIN_SRC := src/main.cpp
C_SRCS   := src/syzygy/tbprobe.c

OBJS     := $(patsubst src/%.cpp,$(OBJ_DIR)/%.o,$(CPP_SRCS)) $(OBJ_DIR)/syzygy/tbprobe.o
MAIN_OBJ := $(OBJ_DIR)/main.o

DEPS     := $(patsubst src/%.cpp,$(OBJ_DIR)/%.d,$(CPP_SRCS)) $(OBJ_DIR)/main.d

CXXFLAGS := -O3 $(BASE_CXXFLAGS) $(ARCH) $(LTO) -DNDEBUG
CFLAGS   := -O3 $(BASE_CFLAGS) $(ARCH) $(LTO) -DNDEBUG

.PHONY: all debug asan tsan perft bench test-unit datagen tuner clean

all: $(TARGET)

$(TARGET): $(OBJS) $(MAIN_OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@

$(OBJ_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(OBJ_DIR)/syzygy/tbprobe.o: src/syzygy/tbprobe.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

debug:
	$(MAKE) clean
	$(MAKE) CXXFLAGS="-g -O0 $(BASE_CXXFLAGS)" CFLAGS="-g -O0 $(BASE_CFLAGS)" LTO="" TARGET=$(BUILD_DIR)/voraxis_debug

asan:
	$(MAKE) clean
	$(MAKE) CXXFLAGS="-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer $(BASE_CXXFLAGS)" \
	        CFLAGS="-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer $(BASE_CFLAGS)" \
	        LDFLAGS="-lpthread -fsanitize=address,undefined" \
	        LTO="" TARGET=$(BUILD_DIR)/voraxis_asan

tsan:
	$(MAKE) clean
	$(MAKE) CXXFLAGS="-g -O1 -fsanitize=thread -fno-omit-frame-pointer $(BASE_CXXFLAGS)" \
	        CFLAGS="-g -O1 -fsanitize=thread -fno-omit-frame-pointer $(BASE_CFLAGS)" \
	        LDFLAGS="-lpthread -fsanitize=thread" \
	        LTO="" TARGET=$(BUILD_DIR)/voraxis_tsan

perft: $(TARGET)
	./$(TARGET) test

bench: $(TARGET)
	./$(TARGET) bench 10

test-unit: $(OBJS) tests/unit_tests.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) tests/unit_tests.cpp $(OBJS) $(LDFLAGS) -o $(BUILD_DIR)/unit_tests
	./$(BUILD_DIR)/unit_tests

datagen: $(OBJS) tools/datagen.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) tools/datagen.cpp $(OBJS) $(LDFLAGS) -o $(BUILD_DIR)/datagen

tuner: $(OBJS) tools/tuner.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) tools/tuner.cpp $(OBJS) $(LDFLAGS) -o $(BUILD_DIR)/tuner

clean:
	rm -rf $(OBJ_DIR) $(BUILD_DIR)/voraxis $(BUILD_DIR)/voraxis_debug $(BUILD_DIR)/voraxis_asan $(BUILD_DIR)/voraxis_tsan $(BUILD_DIR)/unit_tests $(BUILD_DIR)/datagen $(BUILD_DIR)/tuner
