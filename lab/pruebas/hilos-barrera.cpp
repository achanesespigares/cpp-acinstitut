#include <barrier>
#include <print>
#include <thread>
#include <vector>

int main() {
    std::barrier meta{2};
    std::vector<int> v(2);
    auto tarea = [&] {
        v[1] = 5;
        meta.arrive_and_wait();
    };
    std::jthread otro{tarea};
    v[0] = 7;
    meta.arrive_and_wait();
    std::println("{}", v[0] + v[1]);
}
