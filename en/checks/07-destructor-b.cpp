#include <string>

class Hall {
public:
    explicit Hall(std::string n) : n_{n} {}
private:
    std::string n_;
};

class Theater {
public:
    Theater() : studio_{"Studio"}, big_{"Big"} {}
private:
    Hall big_;
    Hall studio_;
};

int main() {
    Theater t;
}
