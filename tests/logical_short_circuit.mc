bool mark() {
    return true;
}

bool condition() {
    return false;
}

bool main() {
    bool skippedAnd = condition() && mark();
    bool skippedOr = condition() || mark();
    return skippedAnd || skippedOr;
}
