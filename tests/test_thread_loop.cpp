#include "libiotbatch/thread_loop.hpp"
#include "catch_amalgamated.hpp"
#include <atomic>
#include <chrono>
#include <thread>

using namespace libiotbatch;

TEST_CASE("ThreadLoop basic functionality", "[thread_loop]") {
    std::atomic<int> counter{0};
    
    ThreadLoop loop(std::chrono::milliseconds(50));
    
    REQUIRE_FALSE(loop.isRunning());
    
    loop.start([&counter]() {
        counter++;
    });
    
    REQUIRE(loop.isRunning());
    
    // Wait for a few executions
    std::this_thread::sleep_for(std::chrono::milliseconds(160));
    
    loop.stop();
    
    REQUIRE_FALSE(loop.isRunning());
    REQUIRE(counter.load() >= 2); // Should have executed at least 2-3 times
}

TEST_CASE("ThreadLoop start/stop multiple times", "[thread_loop]") {
    std::atomic<int> counter{0};
    
    ThreadLoop loop(std::chrono::milliseconds(25));
    
    // Start and stop multiple times
    for (int i = 0; i < 3; ++i) {
        REQUIRE_FALSE(loop.isRunning());
        
        loop.start([&counter]() {
            counter++;
        });
        
        REQUIRE(loop.isRunning());
        
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        
        loop.stop();
        
        REQUIRE_FALSE(loop.isRunning());
    }
    
    REQUIRE(counter.load() >= 3); // Should have executed multiple times
}

TEST_CASE("ThreadLoop interval configuration", "[thread_loop]") {
    std::atomic<int> counter{0};
    
    ThreadLoop loop(std::chrono::milliseconds(100));
    
    REQUIRE(loop.getInterval().count() == 100);
    
    loop.setInterval(std::chrono::milliseconds(50));
    REQUIRE(loop.getInterval().count() == 50);
    
    loop.start([&counter]() {
        counter++;
    });
    
    // With 50ms interval, should execute more times in 120ms
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    
    loop.stop();
    
    REQUIRE(counter.load() >= 2);
}

TEST_CASE("ThreadLoop task exception handling", "[thread_loop]") {
    std::atomic<int> counter{0};
    
    ThreadLoop loop(std::chrono::milliseconds(30));
    
    loop.start([&counter]() {
        counter++;
        if (counter.load() == 2) {
            throw std::runtime_error("Test exception");
        }
    });
    
    // Wait long enough for multiple executions including the exception
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    
    loop.stop();
    
    // Should continue executing after exception
    REQUIRE(counter.load() > 2);
}

TEST_CASE("ThreadLoop RAII cleanup", "[thread_loop]") {
    std::atomic<int> counter{0};
    
    {
        ThreadLoop loop(std::chrono::milliseconds(25));
        
        loop.start([&counter]() {
            counter++;
        });
        
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        
        REQUIRE(loop.isRunning());
        // Destructor should clean up automatically
    }
    
    // Give some time to ensure thread is properly stopped
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    int final_count = counter.load();
    
    // Wait a bit more and verify counter doesn't increase
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    REQUIRE(counter.load() == final_count); // Should not increase after destruction
}

TEST_CASE("ThreadLoop immediate stop", "[thread_loop]") {
    std::atomic<int> counter{0};
    
    ThreadLoop loop(std::chrono::milliseconds(1000)); // Long interval
    
    loop.start([&counter]() {
        counter++;
    });
    
    REQUIRE(loop.isRunning());
    
    // Stop immediately without waiting for interval
    loop.stop();
    
    REQUIRE_FALSE(loop.isRunning());
    
    // Counter might be 0 or 1 depending on timing
    REQUIRE(counter.load() <= 1);
}

TEST_CASE("ThreadLoop double start protection", "[thread_loop]") {
    std::atomic<int> counter{0};
    
    ThreadLoop loop(std::chrono::milliseconds(50));
    
    loop.start([&counter]() {
        counter++;
    });
    
    REQUIRE(loop.isRunning());
    
    // Try to start again - should be ignored
    loop.start([&counter]() {
        counter += 10; // Different increment to detect if this runs
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    
    loop.stop();
    
    // Should only increment by 1 each time, not 11
    int final_count = counter.load();
    REQUIRE(final_count >= 2);
    REQUIRE(final_count < 20); // Ensure the second task didn't run
}
