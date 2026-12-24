# Linux, C++17 and libcurl. Run "make test" without external data.
# For timing predictions, use "make ONNXRUNTIME_ROOT=/path/to/onnxruntime".
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
ONNXRUNTIME_ROOT ?= $(wildcard third_party/onnxruntime)
INCLUDES := -Iinclude
CORE := EventStudy Earnings Stock MarketData DataUtils Matrix Bootstrap Gnuplot

ifneq ($(strip $(ONNXRUNTIME_ROOT)),)
BUILD := build/onnx
INCLUDES += -DFRE_WITH_ONNX -isystem "$(ONNXRUNTIME_ROOT)/include"
ONNX_LIBS := -L"$(ONNXRUNTIME_ROOT)/lib" -Wl,-rpath,"$(abspath $(ONNXRUNTIME_ROOT))/lib" -lonnxruntime
CORE += AnnouncementTimingModel
else
BUILD := build/base
endif

OBJECTS := $(addprefix $(BUILD)/,$(addsuffix .o,$(CORE)))
.PHONY: all run test clean validate-model eventstudy validate_model
all: eventstudy

$(BUILD)/%.o: src/%.cpp Makefile
	@mkdir -p $(BUILD)
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) -MMD -MP -c $< -o $@

eventstudy: $(BUILD)/main.o $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(ONNX_LIBS) -lcurl $(LDLIBS) -o $@

run: eventstudy
	./eventstudy $(ARGS)

test: tests/event_study_test.cpp $(OBJECTS)
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) $^ $(LDFLAGS) $(ONNX_LIBS) -lcurl $(LDLIBS) -o $(BUILD)/event_study_test
	$(BUILD)/event_study_test

ifneq ($(strip $(ONNXRUNTIME_ROOT)),)
validate_model: tools/validate_model.cpp $(BUILD)/Earnings.o $(BUILD)/DataUtils.o $(BUILD)/AnnouncementTimingModel.o
	$(CXX) $(CPPFLAGS) $(INCLUDES) $(CXXFLAGS) $^ $(LDFLAGS) $(ONNX_LIBS) $(LDLIBS) -o $@
else
validate_model:
	@echo "Set ONNXRUNTIME_ROOT to the ONNX Runtime distribution directory." >&2
	@exit 1
endif

validate-model: validate_model
	./validate_model

clean:
	rm -rf build/base build/onnx
	rm -f eventstudy validate_model

-include $(wildcard $(BUILD)/*.d)
