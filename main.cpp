#include <cstdio>
#include "clsCrypto.h"


int main() {
    clsCrypto crypto = clsCrypto(); // Vytvoření instance třídy clsCrypto
    char chSource[256];
    char chDest[256];
    char chPass[256];

    printf("Dešifrovat? (1 - ano, 0 - ne):\n");
    int decrypt;
    scanf("%d", &decrypt);

    printf("Zadejte cestu ke zdrojovému souboru:\n");
    scanf("%s", chSource);

    printf("Zadejte cestu k cílovému souboru:\n");
    scanf("%s", chDest);

    printf("Zadejte heslo:\n");
    scanf("%s", chPass);

    if (crypto.SetPass(chPass)) // Nastavení hesla pro šifrování
    {
        if (decrypt) // Pokud uživatel zvolil dešifrování
        {
            if (crypto.Decrypt(chSource, chDest)) // Dešifrování souboru
            {
                printf("Soubor byl úspěšně dešifrován.\n");
            }
            else
            {
                printf("Chyba při dešifrování souboru.\n");
            }
        }
        else // Pokud uživatel zvolil šifrování
        {
            if (crypto.Encrypt(chSource, chDest)) // Šifrování souboru
            {
                printf("Soubor byl úspěšně zašifrován.\n");
            }
            else
            {
                printf("Chyba při šifrování souboru.\n");
            }
        }
    }
    else
    {
        printf("Chyba při nastavování hesla.\n");
    }

    return 0;
}