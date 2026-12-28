#include <mutex>
#include <print>
#include <thread>

// Section 3 with a million sales per thread: with the lock, none is lost.
int main() {
    int sold = 0;
    std::mutex box_office;
    const auto sell = [&sold, &box_office] {
        for (int i = 0; i < 1'000'000; i++) {
            const std::lock_guard turn{box_office};
            sold++;
        }
    };
    {
        std::jthread ana{sell};
        std::jthread luis{sell};
    }
    std::println("Sold: {}", sold);
}
