#include <print>

int main() {
    const int aforo{200};
    const int vendidas{196};
    if (const int libres{aforo - vendidas}; libres > 0) {
        std::println("Quedan {}", libres);
    }
    const int precio{vendidas > 150 ? 20 : 15};
    std::println("{} euros", precio);
}
