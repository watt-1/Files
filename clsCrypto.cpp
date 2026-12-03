#include "clsCrypto.h"

// ---------------------------------------------------------------
// konstruktor
// ---------------------------------------------------------------
clsCrypto::clsCrypto(void)
{

}


// ---------------------------------------------------------------
// destruktor
// ---------------------------------------------------------------
clsCrypto::~clsCrypto(void)
{
    
}



// ---------------------------------------------------------------
// Zašifruje soubor
// ---------------------------------------------------------------
namespace {
constexpr std::size_t blockSize = 16;

std::FILE* openFile(const char* path, const char* mode)
{
    std::FILE* file = std::fopen(path, mode);
    if (!file) std::printf("Chyba při otevírání souboru: %s\n", path);
    return file;
}

bool writeFile(const char* path, const std::string& data)
{
    std::FILE* file = openFile(path, "wb");
    if (!file) return false;
    const bool written = std::fwrite(data.data(), 1, data.size(), file) == data.size();
    return std::fclose(file) == 0 && written;
}
}

bool clsCrypto::Encrypt(const char* chSource, const char* chDest)
{
    std::FILE* source = openFile(chSource, "rb");
    if (!source) return false;
    char block[blockSize];
    std::string encrypted;
    std::size_t count;
    while ((count = std::fread(block, 1, blockSize, source)) == blockSize) {
        encrypted += m_aes.encrypt(std::string(block, blockSize));
    }
    const bool readOk = !std::ferror(source);
    std::fclose(source);
    if (!readOk) return false;

    // PKCS#7 patří do otevřených dat, i když vyplní celý nový blok.
    const std::size_t padding = blockSize - count;
    std::memset(block + count, static_cast<int>(padding), padding);
    encrypted += m_aes.encrypt(std::string(block, blockSize));
    return writeFile(chDest, encrypted);
}

// ---------------------------------------------------------------
// Dešifruje soubor
// ---------------------------------------------------------------
bool clsCrypto::Decrypt(const char* chSource, const char* chDest)
{
    std::FILE* source = openFile(chSource, "rb");
    if (!source) return false;
    char block[blockSize];
    std::string decrypted;
    std::size_t count;
    while ((count = std::fread(block, 1, blockSize, source)) == blockSize) {
        decrypted += m_aes.decrypt(std::string(block, blockSize));
    }
    const bool readOk = !std::ferror(source);
    std::fclose(source);
    if (!readOk || count != 0 || decrypted.empty()) return false;

    const auto padding = static_cast<unsigned char>(decrypted.back());
    if (padding == 0 || padding > blockSize || padding > decrypted.size()) return false;
    for (std::size_t i = decrypted.size() - padding; i < decrypted.size(); ++i) {
        if (static_cast<unsigned char>(decrypted[i]) != padding) return false;
    }
    decrypted.resize(decrypted.size() - padding);
    return writeFile(chDest, decrypted);
}

// ---------------------------------------------------------------
// Nastaví heslo pro šifrování
// ---------------------------------------------------------------
bool clsCrypto::SetPass(const char * chPass)
{
    std::string key = chPass;
    // doplnění nul na délku 32 znaků
    while (key.size() < 32) {
        key += "0";
    }

    m_aes.setkey(key);

    return true;
}
