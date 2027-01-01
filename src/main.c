#include <stdlib.h>
#include <time.h>
#include <direct.h>
#include "ecg.h"

int main(void)
{
    srand(time(NULL));
    _mkdir("resultats");
    return lancer_serveur(8765);
}
