int side() {
    return 2;
}

int main() {
    int x = 4;
    int sum = x + 0;
    int product = x * 1;
    int quotient = x / 1;
    int effect = side() + 0;
    float widened = 0.0 + x;
    if (true) {
        sum = sum - 0;
    } else {
        sum = 99;
    }
    if (false) {
        sum = 98;
    } else {
        sum = sum + 0;
    }
    while (false) {
        sum = 100;
    }
    return sum + product + quotient + effect;
}
