// Faktorijel broja n za n >= 0.
int faktorijel(int n) {
    int rezultat = 1;
    while (n > 1) {
        rezultat = rezultat * n;
        n = n - 1;
    }
    return rezultat;
}

int main() {
    int broj = 0o10;
    if (broj < 0) {
        print("Broj mora biti nenegativan.");
        return 1;
    }

    print(faktorijel(broj)); // 120
    return 0;
}
