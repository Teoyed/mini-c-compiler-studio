bool main() {
    int a = 2;
    int b = 3;
    bool different = a != b;
    bool ordered = a <= b;
    bool reverse = b >= a;
    return different == ordered;
}

bool folded() {
    bool notEqual = 1 != 2;
    bool lessEqual = 1 <= 2;
    bool greaterEqual = 2 >= 1;
    return notEqual == lessEqual;
}
