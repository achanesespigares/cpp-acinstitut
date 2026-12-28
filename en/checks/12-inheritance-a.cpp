#include <memory>
#include <print>
#include <string>
#include <vector>

class Light1 {
public:
    explicit Light1(std::string name) : name_{std::move(name)} {}
private:
    std::string name_;
};
class Spotlight1 : public Light1 {
public:
    Spotlight1(std::string name, int degrees) : Light1{std::move(name)}, degrees_{degrees} {}
private:
    int degrees_;
};

class Light2 { public: void turn_on() const {} };
class Spotlight2 : public Light2 { public: void turn_on() const {} };

class Light {
public:
    virtual void turn_on() const { std::println("Some light or other turns on"); }
    virtual ~Light() = default;
};
class Spotlight : public Light {
public:
    void turn_on() const override { std::println("The spotlight turns on, with a narrow beam"); }
};
class Projector : public Light {
public:
    void turn_on() { std::println("The projector turns on, and out comes the image"); }
};

struct LightN { ~LightN() { std::println("a Light dies"); } };
struct SpotlightN : LightN { ~SpotlightN() { std::println("a Spotlight dies"); } };

int main() {
    std::println("sizeof: Light1 {} Spotlight1 {} · Light2 {} Spotlight2 {} · Light {} Spotlight {}", sizeof(Light1), sizeof(Spotlight1), sizeof(Light2), sizeof(Spotlight2), sizeof(Light), sizeof(Spotlight));
    Spotlight f;
    f.turn_on();
    Light& l = f;
    l.turn_on();
    Light* p = &f;
    p->turn_on();
    Light copy = f;
    copy.turn_on();
    std::println("-- exercise 3");
    Projector backdrop;
    const Light& lf = backdrop;
    lf.turn_on();
    std::println("-- unique_ptr without a virtual destructor");
    { std::unique_ptr<LightN> u = std::make_unique<SpotlightN>(); }
    std::println("-- shared_ptr without a virtual destructor");
    { std::shared_ptr<LightN> s = std::make_shared<SpotlightN>(); }
}
