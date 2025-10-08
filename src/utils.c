#include <string.h>
#include "utils.h"

const char ALFABETO[] = "0123456789abcdefghijklmnopqrstuvwxyz";
const char HOSTNAME_OBJETIVO[] = "host-A-0abc123";

int is_alive_sim(const char *hostname) {
    return strcmp(hostname, HOSTNAME_OBJETIVO) == 0;
}

void numero_a_sufijo(long long num, char *sufijo) {
    for (int i = LONGITUD_SUFIJO - 1; i >= 0; i--) {
        sufijo[i] = ALFABETO[num % BASE];
        num /= BASE;
    }
    sufijo[LONGITUD_SUFIJO] = '\0';
}
