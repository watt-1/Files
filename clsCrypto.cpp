#include "clsCrypto.h"

// ---------------------------------------------------------------
// konstruktor
// ---------------------------------------------------------------
clsCrypto::clsCrypto(void)
{
    // inicializace hesla na prázdný řetězec
    m_chPass[0] = '\0';
}


// ---------------------------------------------------------------
// destruktor
// ---------------------------------------------------------------
clsCrypto::~clsCrypto(void)
{

}


bool clsCrypto::Encrypt(const char * chSource, const char * chDest)
{
    if (strlen(m_chPass) == 0) {
        printf("Heslo nebylo nastaveno!\n");
        return false;
    }

    FILE* p_mFileSource;
    FILE* p_mFileDest;
    char lchBuffer;
    int lintCount;
    
    p_mFileSource = fopen(chSource, "r");

    if (p_mFileSource == nullptr) {
        printf("Chyba při otevírání zdrojového souboru: %s\n", chSource);
        return false;
    }

    p_mFileDest = fopen(chDest, "w");

    do {
        lintCount = fread(&lchBuffer, sizeof(char), 1, p_mFileSource);
        if (lintCount > 0) {
            printf("%c", lchBuffer);

            lchBuffer = EncryptXOR(lchBuffer);

            fwrite(&lchBuffer, sizeof(char), lintCount, p_mFileDest);
        }
    } while (lintCount > 0);

    fflush(p_mFileDest);

    fclose(p_mFileSource);
    fclose(p_mFileDest);
    

    return true;
}

bool clsCrypto::Decrypt(const char * chSource, const char * chDest)
{
    if (strlen(m_chPass) == 0) {
        printf("Heslo nebylo nastaveno!\n");
        return false;
    }

    FILE* p_mFileSource;
    FILE* p_mFileDest;
    char lchBuffer;
    int lintCount;
    
    p_mFileSource = fopen(chSource, "r");
    p_mFileDest = fopen(chDest, "w");

    do {
        lintCount = fread(&lchBuffer, sizeof(char), 1, p_mFileSource);
        if (lintCount > 0) {
            printf("%c", lchBuffer);

            DecryptXOR(lchBuffer);

            fwrite(&lchBuffer, sizeof(char), lintCount, p_mFileDest);
        }
    } while (lintCount > 0);

    fflush(p_mFileDest);

    fclose(p_mFileSource);
    fclose(p_mFileDest);
    

    return true;
}

char clsCrypto::EncryptXOR(char chSource)
{
    return chSource ^ m_chPass[0];
}

char clsCrypto::DecryptXOR(char chSource)
{
    // XOR je symetrická operace, takže dešifrování je stejné jako šifrování
    return EncryptXOR(chSource);
}

bool clsCrypto::SetPass(const char * chPass)
{
    strcpy(m_chPass, chPass);

    return true;
}