int obrni(int x) {
    return -x;
}

bool obrni(bool x) {
    return !x;
}

int main() {
    int x = 0x0A;
    bool aktivan = obrni(false);

    if (aktivan) {
        int x = x + 0o2;
        print(obrni(x)); 
    } else {
        string poruka = "Nije aktivan";
        print(poruka);
    }

    print(x);
    while (x > 0) {
        int korak = 2;
        x = x - korak;
    }
    return x;
}
