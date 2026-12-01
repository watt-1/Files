#pragma once
#include <cstring>
#include <cstdio>

class clsCrypto
{
public:
    clsCrypto(void);        // konstrukto
    ~clsCrypto(void);       // destruktor
    bool Encrypt(const char * chSource, const char * chDest);
    bool Decrypt(const char * chSource, const char * chDest);
    bool SetPass(const char * chPass);
private:
    char m_chPass[256];
    char EncryptXOR(char chSource);
    char DecryptXOR(char chSource);
};