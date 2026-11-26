#include <iostream>
#include "member3/fuzz_engine.h"
#include "mocks/mock_input_generator.h"
#include "mocks/mock_parser.h"
#include "mocks/mock_result_sink.h"

using namespace fuzzguard;

int main() {
    MockInputGenerator generator(1000);
    MockParser         parser;
    MockResultSink     sink;
    FuzzEngine         engine(generator, parser, sink, EngineConfig(16, 1000, 4));

    std::cout << "Running GUIDED fuzzing with mock components...\n\n";
    engine.runGuided();

    engine.printReport(std::cout);
    std::cout << "Crash records received by the sink: " << sink.crashCount() << "\n";
    return 0;
}