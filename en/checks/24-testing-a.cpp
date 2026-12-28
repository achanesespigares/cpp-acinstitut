#include <chrono>
#include <print>

// The fixed version compared with the library's, year by year, from 1 to 9999.
bool is_leap(int year) {
    if (year % 400 == 0) {
        return true;
    }
    if (year % 100 == 0) {
        return false;
    }
    return year % 4 == 0;
}

int main() {
    int distinct = 0;
    for (int year = 1; year <= 9999; year++) {
        if (is_leap(year) != std::chrono::year{year}.is_leap()) {
            distinct++;
        }
    }
    std::println("Years in which they disagree: {}", distinct);
}
