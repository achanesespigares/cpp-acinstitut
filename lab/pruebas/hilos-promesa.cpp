#include <future>
#include <print>
#include <thread>

int main() {
    std::promise<int> p;
    std::future<int> f = p.get_future();
    auto tarea = [&p] {
        int x = 6 * 7;
        p.set_value(x);
    };
    std::jthread t{tarea};
    int r = f.get();
    std::println("r = {}", r);
}
