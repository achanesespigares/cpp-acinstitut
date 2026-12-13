// Comprobación del capítulo 26: las soluciones, los hilos, la versión sin tabla y los datos del texto.
// Necesita quijote.txt en su carpeta (26-palabras-a.copia). Con el argumento «hilos», solo los hilos
// (para ThreadSanitizer).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

std::string lee_todo(const std::string& nombre) {
    std::ifstream f{nombre, std::ios::binary};
    if (!f) {
        throw std::runtime_error{"No se puede leer " + nombre};
    }
    std::string texto(std::filesystem::file_size(nombre), '\0');
    f.read(texto.data(), texto.size());
    return texto;
}

int letra(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

void minusculas(std::string& t) {
    for (std::size_t i = 0; i < t.size(); i++) {
        const int k = letra(t, i);
        if (k == 1 && t[i] <= 'Z') {
            t[i] += 'a' - 'A';
        }
        if (k == 2) {
            i++;
            if (static_cast<unsigned char>(t[i]) <= 0x9E) {
                t[i] += 0x20;
            }
        }
    }
}

std::vector<std::string_view> palabras(std::string_view t) {
    std::vector<std::string_view> todas;
    std::size_t i = 0;
    while (i < t.size()) {
        if (letra(t, i) == 0) {
            i++;
        } else {
            const std::size_t inicio = i;
            while (i < t.size() && letra(t, i) > 0) {
                i += letra(t, i);
            }
            todas.push_back(t.substr(inicio, i - inicio));
        }
    }
    return todas;
}

struct Cuenta {
    std::string_view palabra;
    long veces;
};

bool antes(const Cuenta& a, const Cuenta& b) {
    if (a.veces != b.veces) {
        return a.veces > b.veces;
    }
    return a.palabra < b.palabra;
}

template <typename Mapa> std::vector<Cuenta> ordena(const Mapa& veces) {
    std::vector<Cuenta> lista;
    lista.reserve(veces.size());
    for (const auto& [palabra, n] : veces) {
        lista.push_back({palabra, n});
    }
    std::ranges::sort(lista, antes);
    return lista;
}

// La de la sección 4.
std::vector<Cuenta> cuenta(const std::vector<std::string_view>& todas) {
    std::unordered_map<std::string_view, long> veces;
    for (const std::string_view p : todas) {
        veces[p]++;
    }
    return ordena(veces);
}

// Sección 8: contar según se parte, con reserve.
std::vector<Cuenta> cuenta(std::string_view t, long& total) {
    std::unordered_map<std::string_view, long> veces;
    veces.reserve(32768);
    std::size_t i = 0;
    while (i < t.size()) {
        if (letra(t, i) == 0) {
            i++;
        } else {
            const std::size_t inicio = i;
            while (i < t.size() && letra(t, i) > 0) {
                i += letra(t, i);
            }
            veces[t.substr(inicio, i - inicio)]++;
            total++;
        }
    }
    return ordena(veces);
}

// Sección 9: el mismo bucle, sin reserve, devolviendo la tabla.
std::unordered_map<std::string_view, long> veces_de(std::string_view t, long& total) {
    std::unordered_map<std::string_view, long> veces;
    std::size_t i = 0;
    while (i < t.size()) {
        if (letra(t, i) == 0) {
            i++;
        } else {
            const std::size_t inicio = i;
            while (i < t.size() && letra(t, i) > 0) {
                i += letra(t, i);
            }
            veces[t.substr(inicio, i - inicio)]++;
            total++;
        }
    }
    return veces;
}

std::size_t avanza(std::string_view t, std::size_t m) {
    while (m < t.size() && (letra(t, m) > 0 || (static_cast<unsigned char>(t[m]) & 0xC0) == 0x80)) {
        m++;
    }
    return m;
}

std::size_t corte(std::string_view t) {
    std::size_t m = t.size() / 2;
    while (m < t.size() && (letra(t, m) > 0 || (static_cast<unsigned char>(t[m]) & 0xC0) == 0x80)) {
        m++;
    }
    return m;
}

// Sección 10: sin tabla.
std::vector<Cuenta> cuenta_sin_tabla(std::vector<std::string_view> todas) {
    std::ranges::sort(todas);
    std::vector<Cuenta> lista;
    for (std::size_t i = 0; i < todas.size();) {
        std::size_t j = i;
        while (j < todas.size() && todas[j] == todas[i]) {
            j++;
        }
        lista.push_back({todas[i], static_cast<long>(j - i)});
        i = j;
    }
    std::ranges::sort(lista, antes);
    return lista;
}

// Ejercicio 8.
struct Djb2 {
    std::size_t operator()(std::string_view s) const {
        std::size_t h = 5381;
        for (const unsigned char c : s) {
            h = h * 33 + c;
        }
        return h;
    }
};

template <typename Mapa> void cubetas(const char* nombre, const Mapa& v) {
    std::size_t vacias = 0;
    std::size_t mayor = 0;
    for (std::size_t b = 0; b < v.bucket_count(); b++) {
        vacias += v.bucket_size(b) == 0;
        mayor = std::max(mayor, v.bucket_size(b));
    }
    std::println("{}: {} cubetas, {} vacías, la más llena con {}, {:.3f} palabras por cubeta",
                 nombre, v.bucket_count(), vacias, mayor, v.load_factor());
}

void escribe(const char* titulo, long total, const std::vector<Cuenta>& lista) {
    std::println("== {}", titulo);
    std::println("{} palabras, {} distintas", total, lista.size());
    for (std::size_t j = 0; j < 10 && j < lista.size(); j++) {
        std::println("{:7} {}", lista[j].veces, lista[j].palabra);
    }
}

// Sección 9 (y ejercicio 7): contar en varios hilos, cortando en los puntos dados.
std::vector<Cuenta> en_hilos(std::string_view t, const std::vector<std::size_t>& cortes, long& total) {
    std::vector<std::size_t> bordes{0};
    bordes.insert(bordes.end(), cortes.begin(), cortes.end());
    bordes.push_back(t.size());
    const std::size_t n = bordes.size() - 1;
    std::vector<long> totales(n, 0);
    std::vector<std::unordered_map<std::string_view, long>> tablas(n);
    {
        std::vector<std::jthread> hilos;
        for (std::size_t k = 0; k < n; k++) {
            hilos.emplace_back([&tablas, &totales, t, &bordes, k] {
                tablas[k] = veces_de(t.substr(bordes[k], bordes[k + 1] - bordes[k]), totales[k]);
            });
        }
    }
    for (std::size_t k = 1; k < n; k++) {
        for (const auto& [palabra, veces] : tablas[k]) {
            tablas[0][palabra] += veces;
        }
    }
    for (const long x : totales) {
        total += x;
    }
    return ordena(tablas[0]);
}

int main(int argc, char** argv) {
    std::string texto = lee_todo("quijote.txt");
    const std::string original = texto;
    minusculas(texto);
    const std::string_view t = texto;

    if (argc > 1 && std::string_view{argv[1]} == "hilos") {
        long total = 0;
        const std::vector<Cuenta> dos = en_hilos(t, {corte(t)}, total);
        escribe("dos hilos", total, dos);
        return 0;
    }

    const std::vector<std::string_view> todas = palabras(texto);
    const std::vector<Cuenta> lista = cuenta(todas);
    escribe("sección 5", static_cast<long>(todas.size()), lista);

    {
        long total = 0;
        const std::vector<Cuenta> l8 = cuenta(t, total);
        escribe("sección 8, contar según se parte", total, l8);
    }

    std::println("== sección 9");
    std::println("mitad {} · corte {}", t.size() / 2, corte(t));
    std::println("alrededor de la mitad: «{}»", original.substr(t.size() / 2 - 9, 18));
    {
        long total = 0;
        const std::vector<Cuenta> dos = en_hilos(t, {corte(t)}, total);
        escribe("dos hilos", total, dos);
        long mal = 0;
        const auto partida = en_hilos(t, {t.size() / 2}, mal);
        std::println("cortando en la mitad justa: {} palabras, {} distintas", mal, partida.size());
    }

    escribe("sección 10, sin tabla", static_cast<long>(todas.size()), cuenta_sin_tabla(todas));

    std::println("== ejercicio 1");
    for (const std::string_view nombre : {"quijote", "sancho", "dulcinea", "rocinante", "trujamán"}) {
        const auto p = std::ranges::find(lista, nombre, &Cuenta::palabra);
        std::println("{}: {} veces, puesto {}", nombre, p->veces, p - lista.begin() + 1);
    }

    std::println("== ejercicio 2");
    {
        const std::vector<std::string_view> sin = palabras(original);
        const auto l2 = cuenta(sin);
        escribe("sin minúsculas", static_cast<long>(sin.size()), l2);
        for (const std::string_view nombre : {"Que", "Sancho"}) {
            const auto p = std::ranges::find(l2, nombre, &Cuenta::palabra);
            std::println("{}: {} veces", nombre, p->veces);
        }
    }

    std::println("== ejercicio 3");
    const Cuenta larga = std::ranges::max(lista, {}, [](const Cuenta& c) { return c.palabra.size(); });
    std::println("{}, {} bytes", larga.palabra, larga.palabra.size());

    std::println("== ejercicio 4");
    {
        std::unordered_map<std::string_view, long> veces;
        for (const std::string_view p : todas) {
            veces[p]++;
        }
        std::vector<Cuenta> l4;
        for (const auto& [palabra, n] : veces) {
            l4.push_back({palabra, n});
        }
        std::ranges::partial_sort(l4, l4.begin() + 10, [](const Cuenta& a, const Cuenta& b) {
            if (a.veces != b.veces) {
                return a.veces > b.veces;
            }
            return a.palabra < b.palabra;
        });
        bool iguales = true;
        for (std::size_t j = 0; j < 10; j++) {
            iguales = iguales && l4[j].palabra == lista[j].palabra && l4[j].veces == lista[j].veces;
        }
        std::println("partial_sort, las diez primeras iguales: {}", iguales);
    }

    std::println("== ejercicio 5");
    std::println("una sola vez: {}", std::ranges::count_if(lista, [](const Cuenta& c) { return c.veces == 1; }));

    std::println("== ejercicio 7");
    {
        const std::size_t c1 = avanza(t, t.size() / 3);
        const std::size_t c2 = avanza(t, 2 * t.size() / 3);
        std::println("cortes en {} y {}", c1, c2);
        long total = 0;
        const std::vector<Cuenta> tres = en_hilos(t, {c1, c2}, total);
        escribe("tres hilos", total, tres);
    }

    std::println("== ejercicio 8");
    {
        std::unordered_map<std::string_view, long> a;
        std::unordered_map<std::string_view, long, Djb2> b;
        std::vector<std::size_t> crece{a.bucket_count()};
        for (const std::string_view p : todas) {
            a[p]++;
            b[p]++;
            if (a.bucket_count() != crece.back()) {
                crece.push_back(a.bucket_count());
            }
        }
        cubetas("std::hash", a);
        cubetas("djb2", b);
        std::println("al azar, vacías: {:.0f}", static_cast<double>(a.bucket_count()) * std::exp(-a.load_factor()));
        escribe("con djb2", static_cast<long>(todas.size()), ordena(b));
        std::print("cubetas al crecer:");
        for (const std::size_t c : crece) {
            std::print(" {}", c);
        }
        std::println(" ({} ampliaciones)", crece.size() - 1);
    }

    std::println("== conexiones: palabras distintas según se lee");
    {
        std::unordered_set<std::string_view> vistas;
        for (std::size_t j = 0; j < todas.size(); j++) {
            vistas.insert(todas[j]);
            if (j + 1 == 10'000 || j + 1 == 100'000 || j + 1 == todas.size()) {
                std::println("{} palabras: {} distintas", j + 1, vistas.size());
            }
        }
    }

    std::println("== tamaños");
    std::println("string_view {} bytes · string {} bytes, {} caben dentro", sizeof(std::string_view), sizeof(std::string),
                 std::string{}.capacity());
    long largas = 0;
    std::unordered_set<std::string_view> distintas_largas;
    for (const std::string_view p : todas) {
        if (p.size() > 15) {
            largas++;
            distintas_largas.insert(p);
        }
    }
    std::println("palabras de más de 15 bytes: {} veces, {} distintas", largas, distintas_largas.size());
}
