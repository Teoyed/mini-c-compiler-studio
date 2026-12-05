bool mark() {
    return true;
}

bool main() {
    bool skippedAnd = false && mark();
    bool skippedOr = true || mark();
    return skippedAnd || skippedOr;
}
