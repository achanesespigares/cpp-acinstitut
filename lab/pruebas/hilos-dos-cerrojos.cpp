#include <mutex>
#include <print>
#include <thread>

std::mutex a, b;
int total = 0;

void suma(int n) {
    std::scoped_lock g{a, b};
    total += n;
}

int main() {
    std::thread t1{suma, 3};
    std::thread t2{suma, 4};
    t1.join();
    t2.join();
    std::println("total = {}", total);
}
