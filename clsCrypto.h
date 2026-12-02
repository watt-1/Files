#pragma once
#include <cstring>
#include <cstdio>
#include "Encryptions/Encryptions/AES.h"

class clsCrypto
{
public:
    clsCrypto(void);        // konstrukto
    ~clsCrypto(void);       // destruktor
    bool Encrypt(const char * chSource, const char * chDest);
    bool Decrypt(const char * chSource, const char * chDest);
    bool SetPass(const char * chPass);
private:
    AES m_aes;
};