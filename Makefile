CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -Iinclude -I.
BUILD    := build

COMMON_HDR := include/common/types.h include/common/interfaces.h
MOCK_HDR   := mocks/mock_input_generator.h mocks/mock_parser.h mocks/mock_result_sink.h
M3_SRC     := $(wildcard src/member3/*.cpp)
M3_HDR     := $(wildcard include/member3/*.h)

all: $(BUILD)/test_step0 $(BUILD)/test_circular_queue $(BUILD)/test_hash_map $(BUILD)/test_max_heap $(BUILD)/test_coverage_monitor $(BUILD)/test_fuzz_stats $(BUILD)/test_mocks $(BUILD)/test_executor $(BUILD)/test_fuzz_engine $(BUILD)/test_guided $(BUILD)/test_compare $(BUILD)/demo_blind $(BUILD)/demo_guided $(BUILD)/compare

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_step0: tests/test_step0.cpp $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD)/test_circular_queue: tests/test_circular_queue.cpp src/member3/circular_queue.cpp include/member3/circular_queue.h $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_circular_queue.cpp src/member3/circular_queue.cpp -o $@

$(BUILD)/test_hash_map: tests/test_hash_map.cpp src/member3/hash_map.cpp include/member3/hash_map.h $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_hash_map.cpp src/member3/hash_map.cpp -o $@

$(BUILD)/test_max_heap: tests/test_max_heap.cpp src/member3/max_heap.cpp include/member3/max_heap.h $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_max_heap.cpp src/member3/max_heap.cpp -o $@

$(BUILD)/test_coverage_monitor: tests/test_coverage_monitor.cpp src/member3/coverage_monitor.cpp src/member3/hash_map.cpp include/member3/coverage_monitor.h include/member3/hash_map.h $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_coverage_monitor.cpp src/member3/coverage_monitor.cpp src/member3/hash_map.cpp -o $@

$(BUILD)/test_fuzz_stats: tests/test_fuzz_stats.cpp src/member3/fuzz_stats.cpp include/member3/fuzz_stats.h $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_fuzz_stats.cpp src/member3/fuzz_stats.cpp -o $@

$(BUILD)/test_mocks: tests/test_mocks.cpp $(MOCK_HDR) $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_mocks.cpp -o $@

$(BUILD)/test_executor: tests/test_executor.cpp $(M3_SRC) $(M3_HDR) $(MOCK_HDR) $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_executor.cpp $(M3_SRC) -o $@

$(BUILD)/test_fuzz_engine: tests/test_fuzz_engine.cpp $(M3_SRC) $(M3_HDR) $(MOCK_HDR) $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_fuzz_engine.cpp $(M3_SRC) -o $@

$(BUILD)/test_guided: tests/test_guided.cpp $(M3_SRC) $(M3_HDR) $(MOCK_HDR) $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_guided.cpp $(M3_SRC) -o $@

$(BUILD)/test_compare: tests/test_compare.cpp $(M3_SRC) $(M3_HDR) $(MOCK_HDR) $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_compare.cpp $(M3_SRC) -o $@

$(BUILD)/demo_blind: apps/demo_blind.cpp $(M3_SRC) $(M3_HDR) $(MOCK_HDR) $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) apps/demo_blind.cpp $(M3_SRC) -o $@

$(BUILD)/demo_guided: apps/demo_guided.cpp $(M3_SRC) $(M3_HDR) $(MOCK_HDR) $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) apps/demo_guided.cpp $(M3_SRC) -o $@

$(BUILD)/compare: apps/compare.cpp $(M3_SRC) $(M3_HDR) $(MOCK_HDR) $(COMMON_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) apps/compare.cpp $(M3_SRC) -o $@

test: all
	./$(BUILD)/test_step0
	./$(BUILD)/test_circular_queue
	./$(BUILD)/test_hash_map
	./$(BUILD)/test_max_heap
	./$(BUILD)/test_coverage_monitor
	./$(BUILD)/test_fuzz_stats
	./$(BUILD)/test_mocks
	./$(BUILD)/test_executor
	./$(BUILD)/test_fuzz_engine
	./$(BUILD)/test_guided
	./$(BUILD)/test_compare

demo: $(BUILD)/demo_blind $(BUILD)/demo_guided
	./$(BUILD)/demo_blind
	./$(BUILD)/demo_guided

compare: $(BUILD)/compare
	./$(BUILD)/compare

clean:
	rm -rf $(BUILD)

.PHONY: all test demo compare clean