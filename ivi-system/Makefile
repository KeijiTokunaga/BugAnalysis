CXX      ?= c++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Werror -Iinclude
PORT     ?= 8080

BUILD_DIR := build
LIB_SRCS  := \
	src/ivi_types.cpp \
	src/vehicle_if.cpp \
	src/audio_focus.cpp \
	src/phone_bt.cpp \
	src/media_player.cpp \
	src/navi_engine.cpp \
	src/voice_recognition.cpp \
	src/hmi_display.cpp \
	src/camera_overlay.cpp \
	src/ota_config.cpp \
	src/profile_manager.cpp \
	src/phone_link.cpp \
	src/ivi_head_unit.cpp \
	src/ivi_controller.cpp \
	src/http_server.cpp

LIB_OBJS   := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(LIB_SRCS))
SIM_OBJ    := $(BUILD_DIR)/main.o
SERVER_OBJ := $(BUILD_DIR)/server_main.o
TEST_OBJ   := $(BUILD_DIR)/ivi_test.o

.PHONY: all server run run-baseline run-web test clean

all: ivi_sim ivi_test ivi_server

server: ivi_server

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_OBJ): tests/ivi_test.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

ivi_sim: $(LIB_OBJS) $(SIM_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

ivi_server: $(LIB_OBJS) $(SERVER_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

ivi_test: $(LIB_OBJS) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

run: ivi_sim
	./ivi_sim

run-baseline: ivi_sim
	./ivi_sim --baseline

run-web: ivi_server
	./ivi_server --port $(PORT) --web web

test: ivi_test
	./ivi_test

clean:
	rm -rf $(BUILD_DIR) ivi_sim ivi_test ivi_server
