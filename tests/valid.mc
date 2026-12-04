int sum(int a, int b) { return a + b; }
int main() {
    int x = 2 + 3 * 4;
    if (x > 5) x = sum(x, 1); else x = 0;
    while (x > 0) { x = x - 1; }
    return x;
}
