CXX = g++
CXXFLAGS = -std=c++20 -Iutilities/headers -I. -Wall -Wextra -MMD
LIBS = -lpng -lm -L/opt/homebrew/lib

BUILD_DIR = build
TARGET = game
TEST_TARGET = run_tests

SRCS = main.cpp \
       Inventory.cpp \
       $(wildcard utilities/*.cpp) \
       $(wildcard abilities/*.cpp) \
       $(wildcard statuses/*.cpp)

OBJS = $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(notdir $(SRCS)))

TEST_OBJS = $(filter-out $(BUILD_DIR)/main.o,$(OBJS)) \
            $(BUILD_DIR)/main_test.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LIBS)

$(TEST_TARGET): $(TEST_OBJS)
	$(CXX) $(TEST_OBJS) -o $(TEST_TARGET) $(LIBS)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

vpath %.cpp utilities abilities statuses .

-include $(OBJS:.o=.d)
-include $(BUILD_DIR)/main_test.d

clean:
	rm -rf $(BUILD_DIR) $(TARGET) $(TEST_TARGET)

.PHONY: all test clean