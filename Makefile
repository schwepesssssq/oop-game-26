CXX = g++
CXXFLAGS = -std=c++20 -Iutilities/headers -I. -Wall -Wextra -MMD
LIBS = -lpng -lm -L/opt/homebrew/lib
BUILD_DIR = build
TARGET = game

SRCS = main.cpp \
       Inventory.cpp \
       $(wildcard utilities/*.cpp) \
       $(wildcard abilities/*.cpp) \
       $(wildcard statuses/*.cpp)

OBJS = $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(notdir $(SRCS)))

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LIBS)

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

vpath %.cpp utilities abilities statuses .

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

.PHONY: all clean