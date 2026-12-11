#include <print>
#include <set>
#include <string>

int main() {
    std::set<std::string> invitados;
    invitados.insert("Luis");
    invitados.insert("Ana");
    const bool nuevo = invitados.insert("Luis").second;
    std::println("¿Luis es nuevo? {}", nuevo);
    invitados.insert("Marta");
    std::println("{}", invitados);
}
