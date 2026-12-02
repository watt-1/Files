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
    std::string lEncryptedData; // proměnná pro uložení zašifrovaných dat
    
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
        }
    } while (lintCount > 0);

    // doplnění paddingu
    int paddingLength = 16 - (lEncryptedData.size() % 16);
    for (int i = 0; i < paddingLength; i++) {
        lEncryptedData.push_back((char)paddingLength);
    }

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
    int paddingLength = lDecryptedData[lDecryptedData.size() - 1];
    for (int i = 0; i < paddingLength; i++) {
        if (lDecryptedData[lDecryptedData.size() - 1] == paddingLength) {
            lDecryptedData.pop_back();
        } else {
            break;
        }
    }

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
