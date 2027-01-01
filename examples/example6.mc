auto f(int x) {
    return x * 2;
}

auto f(bool x) {
    return !x;
}

int main() {
    auto a = f(5);     // int
    auto b = f(true);  // bool
    return 0;
}