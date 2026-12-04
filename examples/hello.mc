int main() {
    int x = 1 + 2 * 3;
    if (true) {
        x = x + 1;
    } else {
        x = 0;
    }
    while (false) {
        x = x - 1;
    }
    return x;
}
