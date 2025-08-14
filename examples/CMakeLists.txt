# Example usage program for libiotbatch

add_executable(example_basic basic_usage.cpp)
target_link_libraries(example_basic libiotbatch)

# add_executable(example_telemetry telemetry_collector.cpp)
# target_link_libraries(example_telemetry libiotbatch)
