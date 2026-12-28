#include <print>
#include <vector>

// Each time a vector without reserve runs out of room, it asks for a block twice as big.
int main() {
    std::vector<int> v;
    std::size_t before = v.capacity();
    int requests = 0;
    for (int i = 0; i < 100; i++) {
        v.push_back(i);
        if (v.capacity() != before) {
            before = v.capacity();
            requests++;
            std::println("capacity {} ({} bytes)", before, before * sizeof(int));
        }
    }
    std::println("{} blocks for 100 numbers", requests);
}
