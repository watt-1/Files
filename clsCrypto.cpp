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
bool clsCrypto::Encrypt(const char * chSource, const char * chDest)
{
    FILE* p_mFileSource; // vstupní soubor
    FILE* p_mFileDest; // výstupní soubor
    char lchBuffer[16]; // buffer pro čtení a šifrování dat ze souboru
    int lintCount; // počet přečtených bajtů
    int lintLastCount; // počet přečtených bajtů při minulém čtení
    std::string lEncryptedData; // proměnná pro uložení zašifrovaných dat
    
    memset(lchBuffer, 0, sizeof(lchBuffer)); // inicializace bufferu na nuly
    lintLastCount = 0;

    // otevření vstupního souboru
    p_mFileSource = fopen(chSource, "r");

    if (p_mFileSource == nullptr) {
        printf("Chyba při otevírání zdrojového souboru: %s\n", chSource);
        return false;
    }

    // otevření výstupního souboru
    p_mFileDest = fopen(chDest, "w");

    if (p_mFileDest == nullptr) {
        printf("Chyba při otevírání cílového souboru: %s\n", chDest);
        fclose(p_mFileSource);
        return false;
    }

    do {
        lintCount = fread(&lchBuffer, sizeof(char), 16, p_mFileSource);

        if (lintCount > 0) {
            // zašifrování dat pomocí AES šifrování
            lEncryptedData += m_aes.encrypt(std::string(lchBuffer, 16));
            lintLastCount = lintCount;
        }

    } while (lintCount > 0);
    
    lchBuffer[0] = 16 - lintLastCount; // počet bajtů, které jsou v posledním bloku navíc

    // v posledním bloku uložit, kolik bajtů má předposlední blok, aby bylo možné správně odstranit padding při dešifrování
    lEncryptedData += m_aes.encrypt(std::string(lchBuffer, 16));

    // zapsání zašifrovaných dat do výstupního souboru
    fwrite(lEncryptedData.c_str(), sizeof(char), lEncryptedData.size(), p_mFileDest);

    // počkat na zapsání dat a zavřít soubory
    fflush(p_mFileDest);
    fclose(p_mFileSource);
    fclose(p_mFileDest);
    
    return true;
}


// ---------------------------------------------------------------
// Dešifruje soubor
// ---------------------------------------------------------------
bool clsCrypto::Decrypt(const char * chSource, const char * chDest)
{
    FILE* p_mFileSource; // vstupní soubor
    FILE* p_mFileDest; // výstupní soubor
    char lchBuffer[16]; // buffer pro čtení a šifrování dat ze souboru
    int lintCount; // počet přečtených bajtů
    std::string lDecryptedData; // proměnná pro uložení dešifrovaných dat
    
    // otevření vstupního souboru
    p_mFileSource = fopen(chSource, "r");

    if (p_mFileSource == nullptr) {
        printf("Chyba při otevírání zdrojového souboru: %s\n", chSource);
        return false;
    }

    // otevření výstupního souboru
    p_mFileDest = fopen(chDest, "w");

    if (p_mFileDest == nullptr) {
        printf("Chyba při otevírání cílového souboru: %s\n", chDest);
        fclose(p_mFileSource);
        return false;
    }
    

    do {
        lintCount = fread(&lchBuffer, sizeof(char), 16, p_mFileSource);

        if (lintCount > 0) {
            // dešifrování dat pomocí AES dešifrování
            lDecryptedData += m_aes.decrypt(std::string(lchBuffer, 16));
        }
    } while (lintCount > 0);

    // odstranění paddingu
    int dataSize = lDecryptedData.size() - 16; // velikost dat bez posledního bloku
    int paddingLength = lDecryptedData[lDecryptedData.size() - 16];
    lDecryptedData.resize(dataSize == 0 ? 0 : (dataSize - paddingLength)); // odstranění paddingu z dešifrovaných dat

    // zapsání dešifrovaných dat do výstupního souboru
    fwrite(lDecryptedData.c_str(), sizeof(char), lDecryptedData.size(), p_mFileDest);

    // počkat na zapsání dat a zavřít soubory
    fflush(p_mFileDest);
    fclose(p_mFileSource);
    fclose(p_mFileDest);
    
    return true;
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
