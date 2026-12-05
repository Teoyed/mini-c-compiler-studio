bool main() {
    bool enabled = true;
    bool denied = false;
    bool result = enabled && !denied || denied;
    return result;
}
