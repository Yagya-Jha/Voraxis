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

.PHONY: all debug asan tsan perft bench test-unit datagen tuner spsa pgo clean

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

spsa:
	@mkdir -p $(BUILD_DIR)
	$(MAKE) CXXFLAGS="-O3 $(BASE_CXXFLAGS) $(ARCH) $(LTO) -DNDEBUG -DSPSA_TUNE" \
	        CFLAGS="-O3 $(BASE_CFLAGS) $(ARCH) $(LTO) -DNDEBUG" \
	        OBJ_DIR=$(BUILD_DIR)/obj_spsa \
	        TARGET=$(BUILD_DIR)/voraxis_spsa

pgo:
	@rm -rf $(BUILD_DIR)/pgo_data $(BUILD_DIR)/obj_pgo
	$(MAKE) CXXFLAGS="-O3 $(BASE_CXXFLAGS) $(ARCH) $(LTO) -DNDEBUG -fprofile-generate=$(CURDIR)/$(BUILD_DIR)/pgo_data" \
	        CFLAGS="-O3 $(BASE_CFLAGS) $(ARCH) $(LTO) -DNDEBUG -fprofile-generate=$(CURDIR)/$(BUILD_DIR)/pgo_data" \
	        LDFLAGS="-lpthread -fprofile-generate=$(CURDIR)/$(BUILD_DIR)/pgo_data" \
	        OBJ_DIR=$(BUILD_DIR)/obj_pgo \
	        TARGET=$(BUILD_DIR)/voraxis_pgo_gen
	./$(BUILD_DIR)/voraxis_pgo_gen bench 10 > /dev/null
	@printf "uci\nsetoption name OwnBook value false\nposition startpos\ngo depth 12\nposition fen r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1\ngo depth 11\nquit\n" | ./$(BUILD_DIR)/voraxis_pgo_gen > /dev/null
	@rm -rf $(BUILD_DIR)/obj_pgo $(BUILD_DIR)/voraxis_pgo_gen
	$(MAKE) CXXFLAGS="-O3 $(BASE_CXXFLAGS) $(ARCH) $(LTO) -DNDEBUG -fprofile-use=$(CURDIR)/$(BUILD_DIR)/pgo_data -fprofile-correction" \
	        CFLAGS="-O3 $(BASE_CFLAGS) $(ARCH) $(LTO) -DNDEBUG -fprofile-use=$(CURDIR)/$(BUILD_DIR)/pgo_data -fprofile-correction" \
	        OBJ_DIR=$(BUILD_DIR)/obj_pgo \
	        TARGET=$(BUILD_DIR)/voraxis_pgo
	@cp $(BUILD_DIR)/voraxis_pgo $(TARGET)
	@rm -rf $(BUILD_DIR)/pgo_data $(BUILD_DIR)/obj_pgo $(BUILD_DIR)/voraxis_pgo

clean:
	rm -rf $(OBJ_DIR) $(BUILD_DIR)/obj_spsa $(BUILD_DIR)/obj_pgo $(BUILD_DIR)/pgo_data $(BUILD_DIR)/voraxis $(BUILD_DIR)/voraxis_debug $(BUILD_DIR)/voraxis_asan $(BUILD_DIR)/voraxis_tsan $(BUILD_DIR)/voraxis_spsa $(BUILD_DIR)/voraxis_pgo $(BUILD_DIR)/voraxis_pgo_gen $(BUILD_DIR)/unit_tests $(BUILD_DIR)/datagen $(BUILD_DIR)/tuner
