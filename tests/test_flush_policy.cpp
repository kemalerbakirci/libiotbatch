#include "libiotbatch/flush_policy.hpp"
#include "catch_amalgamated.hpp"
#include <chrono>
#include <thread>

using namespace libiotbatch;

TEST_CASE("FlushPolicy default state", "[flush_policy]") {
    FlushPolicy policy;
    
    REQUIRE(policy.getMaxItems() == 0);
    REQUIRE(policy.getMaxBytes() == 0);
    REQUIRE(policy.getMaxInterval().count() == 0);
    
    // Should not flush with no limits set
    auto now = std::chrono::steady_clock::now();
    REQUIRE_FALSE(policy.shouldFlush(100, 1000, now));
}

TEST_CASE("FlushPolicy item count limit", "[flush_policy]") {
    FlushPolicy policy;
    policy.setMaxItems(5);
    
    REQUIRE(policy.getMaxItems() == 5);
    
    auto now = std::chrono::steady_clock::now();
    
    REQUIRE_FALSE(policy.shouldFlush(4, 0, now));
    REQUIRE(policy.shouldFlush(5, 0, now));
    REQUIRE(policy.shouldFlush(6, 0, now));
}

TEST_CASE("FlushPolicy byte size limit", "[flush_policy]") {
    FlushPolicy policy;
    policy.setMaxBytes(1000);
    
    REQUIRE(policy.getMaxBytes() == 1000);
    
    auto now = std::chrono::steady_clock::now();
    
    REQUIRE_FALSE(policy.shouldFlush(0, 999, now));
    REQUIRE(policy.shouldFlush(0, 1000, now));
    REQUIRE(policy.shouldFlush(0, 1001, now));
}

TEST_CASE("FlushPolicy time interval limit", "[flush_policy]") {
    FlushPolicy policy;
    policy.setMaxInterval(std::chrono::milliseconds(100));
    
    REQUIRE(policy.getMaxInterval().count() == 100);
    
    auto start_time = std::chrono::steady_clock::now();
    
    // Should not flush immediately
    REQUIRE_FALSE(policy.shouldFlush(0, 0, start_time));
    
    // Wait for the interval to pass
    std::this_thread::sleep_for(std::chrono::milliseconds(110));
    
    // Should flush after interval
    REQUIRE(policy.shouldFlush(0, 0, start_time));
}

TEST_CASE("FlushPolicy multiple conditions", "[flush_policy]") {
    FlushPolicy policy;
    policy.setMaxItems(10);
    policy.setMaxBytes(500);
    policy.setMaxInterval(std::chrono::milliseconds(100));
    
    auto now = std::chrono::steady_clock::now();
    
    // Should flush if any condition is met
    REQUIRE(policy.shouldFlush(10, 0, now)); // Item limit
    REQUIRE(policy.shouldFlush(5, 500, now)); // Byte limit
    
    // Should not flush if no condition is met
    REQUIRE_FALSE(policy.shouldFlush(5, 250, now));
}

TEST_CASE("FlushPolicy thread safety", "[flush_policy]") {
    FlushPolicy policy;
    
    // Start multiple threads modifying policy concurrently
    std::vector<std::thread> threads;
    
    threads.emplace_back([&]() {
        for (int i = 0; i < 1000; ++i) {
            policy.setMaxItems(i);
        }
    });
    
    threads.emplace_back([&]() {
        for (int i = 0; i < 1000; ++i) {
            policy.setMaxBytes(i * 10);
        }
    });
    
    threads.emplace_back([&]() {
        for (int i = 0; i < 1000; ++i) {
            policy.setMaxInterval(std::chrono::milliseconds(i));
        }
    });
    
    threads.emplace_back([&]() {
        auto now = std::chrono::steady_clock::now();
        for (int i = 0; i < 1000; ++i) {
            // Just call shouldFlush to test concurrent reads
            policy.shouldFlush(i, i * 10, now);
        }
    });
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    // No assertions needed - test passes if no crashes occur
}

TEST_CASE("FlushPolicy edge cases", "[flush_policy]") {
    FlushPolicy policy;
    
    SECTION("Zero values") {
        policy.setMaxItems(0);
        policy.setMaxBytes(0);
        policy.setMaxInterval(std::chrono::milliseconds(0));
        
        auto now = std::chrono::steady_clock::now();
        REQUIRE_FALSE(policy.shouldFlush(1000, 1000, now));
    }
    
    SECTION("Large values") {
        policy.setMaxItems(SIZE_MAX);
        policy.setMaxBytes(SIZE_MAX);
        
        auto now = std::chrono::steady_clock::now();
        REQUIRE_FALSE(policy.shouldFlush(1000, 1000, now));
    }
}
