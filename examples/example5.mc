// Isti potpis za oba poziva, ali razliciti tipovi return izraza.
auto izaberi(bool vratiBroj) {
    if (vratiBroj) {
        return 42;
    } else {
        return false;
    }
}

int main() {
    auto broj = izaberi(true);   // Grana koja vraca int.
    auto uslov = izaberi(false); // Grana koja vraca bool.
    return 0;
}
