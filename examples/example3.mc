int main() {
    auto var = f(5);
    auto pozitivan = var > 0;
    if (pozitivan) print(var);
    return 0;
}

auto f(int x) {
    auto rezultat = x * 2;
    return rezultat;
}
