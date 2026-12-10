#include <print>

int main() {
    for (int acto{1}; acto <= 3; ++acto) {
        std::println("Acto {}", acto);
    }
    std::println("La obra tiene {} actos", acto);
}
