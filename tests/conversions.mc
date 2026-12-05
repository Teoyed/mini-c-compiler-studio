float accept(float value);

float accept(float value) {
    return value;
}

float main() {
    int number = 2;
    float local = number;
    local = 3;
    if (number < local) {
        local = number + 0.5;
    }
    return accept(4);
}
