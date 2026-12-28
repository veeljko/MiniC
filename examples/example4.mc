// Dve porudzbine iz iste prodavnice. Sve cene su u dinarima.
int main() {
    auto cenaZaClana = obracunaj(3, true);
    auto cenaZaGosta = obracunaj(2, false);
    auto razlika = cenaZaClana - cenaZaGosta;
    print("Razlika u ceni:");
    print(razlika); // 555
    return 0;
}

auto obracunaj(int brojStavki, bool clan) {
    auto iznos = vrednostKorpe(brojStavki);
    auto usteda = popust(iznos, clan);
    auto poslePopusta = iznos - usteda;
    auto besplatna = imaBesplatnuDostavu(poslePopusta);
    auto dostava = cenaDostave(besplatna);
    auto poruka = opisDostave(besplatna);
    auto ukupno = poslePopusta + dostava;

    print(poruka);
    print(ukupno); // Clan placa 3655, gost 3100.
    return ukupno;
}

auto vrednostKorpe(int brojStavki) {
    auto ukupno = 0;
    auto stavka = 1;
    while (stavka <= brojStavki) {
        // Prva stavka ima jedan komad, druga dva, treca tri.
        auto kolicina = stavka;
        auto iznos = kolicina * cenaKomada(stavka);
        ukupno = ukupno + iznos;
        stavka = stavka + 1;
    }
    return ukupno;
}

// Oba poziva zavise od drugih potpisa funkcije popust.
auto popust(int iznos, bool clan) {
    auto procenat = popust(iznos) + popust(clan);
    auto usteda = iznos * procenat / 100;
    return usteda;
}

auto popust(int iznos) {
    if (iznos >= 4000) return 10;
    return 0;
}

auto popust(bool clan) {
    if (clan) return 5;
    return 0;
}

auto opisDostave(bool besplatna) {
    if (besplatna) return "Besplatna dostava";
    return "Dostava se naplacuje";
}

auto cenaDostave(bool besplatna) {
    if (besplatna) return 0;
    return 300;
}

auto imaBesplatnuDostavu(int iznos) {
    return iznos >= 3500;
}

auto cenaKomada(int stavka) {
    if (stavka == 1) return 1200;
    if (stavka == 2) return 800;
    return 500;
}
