#include "../clsCrypto.h"
#include <exception>
#include <unistd.h>

// The launcher reserves descriptors for a regular input and private staged output.
int main(int argc, char** argv) {
    if (argc != 4) return 2;
    const std::string operation(argv[1]);
    if (operation != "encrypt" && operation != "decrypt") return 2;
    unsigned char length;
    char password[33] = {};
    if (fread(&length, 1, 1, stdin) != 1 || length == 0 || length > 32 ||
        fread(password, 1, length, stdin) != length || memchr(password, 0, length))
        return 2;
    try {
        clsCrypto crypto;
        crypto.SetPass(password);
        std::string input = std::string("/proc/self/fd/") + argv[2];
        std::string output = std::string("/proc/self/fd/") + argv[3];
        bool ok = operation == "encrypt"
            ? crypto.Encrypt(input.c_str(), output.c_str())
            : crypto.Decrypt(input.c_str(), output.c_str());
        if (!ok) return 1;
        return fsync(std::stoi(argv[3])) == 0 ? 0 : 1;
    } catch (const std::exception&) {
        return 2;
    }
}
