CXX      ?= clang++
CXXFLAGS = -std=c++17 -Wall -Wextra -I. -MMD -MP
LDFLAGS  =
LDLIBS   =

BUILD_DIR = build

# Все .cpp из корня, кроме main.cpp и всего, что в tests/ и build/
CORE_SRCS = $(filter-out ./main.cpp,$(shell find . -name '*.cpp' \
              -not -path './$(BUILD_DIR)/*' \
              -not -path './tests/*'))

CORE_OBJS = $(patsubst ./%.cpp,$(BUILD_DIR)/%.o,$(CORE_SRCS))
CORE_DEPS = $(CORE_OBJS:.o=.d)

MAIN_OBJ = $(BUILD_DIR)/main.o
TEST_OBJ = $(BUILD_DIR)/tests/test_main.o

TARGET      = $(BUILD_DIR)/robots
TEST_TARGET = $(BUILD_DIR)/robots_tests

ALL_OBJS = $(MAIN_OBJ) $(TEST_OBJ) $(CORE_OBJS)
ALL_DEPS = $(ALL_OBJS:.o=.d)

all: $(TARGET) $(TEST_TARGET)

$(TARGET): $(MAIN_OBJ) $(CORE_OBJS)
	$(CXX) $^ -o $@ $(LDFLAGS) $(LDLIBS)

$(TEST_TARGET): $(TEST_OBJ) $(CORE_OBJS)
	$(CXX) $^ -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -rf $(BUILD_DIR)

rebuild: clean all

.PHONY: all run test clean rebuild

-include $(ALL_DEPS)
