# University Timetable & Classroom Allocation Engine - Makefile (macOS first, Linux works too)
#   make          -> build GUI app   (build/timetable_gui)
#   make run      -> build + launch GUI
#   make cli      -> headless runner (build/tt_cli)
#   make test     -> unit + integration tests
#   make clean

CXX      ?= clang++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
INC      := -Iinclude -Ithird_party/imgui -Ithird_party/imgui/backends -Isrc/gui

UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
  BREW     := $(shell brew --prefix 2>/dev/null || echo /opt/homebrew)
  GUI_INC  := -I$(BREW)/include
  GUI_LIBS := -L$(BREW)/lib -lglfw -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
  CXXFLAGS += -DGL_SILENCE_DEPRECATION
else
  GUI_INC  := $(shell pkg-config --cflags glfw3 2>/dev/null)
  GUI_LIBS := $(shell pkg-config --libs glfw3 2>/dev/null || echo -lglfw) -lGL -ldl -lpthread
endif

CORE_SRC  := src/core/data.cpp src/core/scheduler.cpp
GUI_SRC   := src/gui/main.cpp src/gui/app.cpp src/gui/lab.cpp src/gui/bench.cpp src/gui/ui.cpp
IMGUI_SRC := third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp third_party/imgui/imgui_tables.cpp \
             third_party/imgui/imgui_widgets.cpp third_party/imgui/backends/imgui_impl_glfw.cpp \
             third_party/imgui/backends/imgui_impl_opengl3.cpp

OBJ_DIR   := build/obj
CORE_OBJ  := $(CORE_SRC:%.cpp=$(OBJ_DIR)/%.o)
GUI_OBJ   := $(GUI_SRC:%.cpp=$(OBJ_DIR)/%.o)
IMGUI_OBJ := $(IMGUI_SRC:%.cpp=$(OBJ_DIR)/%.o)

all: build/timetable_gui

build/timetable_gui: $(CORE_OBJ) $(GUI_OBJ) $(IMGUI_OBJ)
	$(CXX) $^ -o $@ $(GUI_LIBS)
	@echo "Built $@  ->  run with: make run"

build/tt_cli: $(CORE_OBJ) $(OBJ_DIR)/src/cli/main.o
	$(CXX) $^ -o $@

build/tests: $(CORE_OBJ) $(OBJ_DIR)/tests/test_main.o
	$(CXX) $^ -o $@

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INC) $(GUI_INC) -MMD -MP -c $< -o $@

run: build/timetable_gui
	./build/timetable_gui

cli: build/tt_cli
	./build/tt_cli

test: build/tests
	./build/tests

clean:
	rm -rf build

.PHONY: all run cli test clean
-include $(shell find $(OBJ_DIR) -name '*.d' 2>/dev/null)
