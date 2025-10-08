#ifndef UTILS_H
#define UTILS_H

#define LONGITUD_SUFIJO 7
#define BASE 36

extern const char ALFABETO[];
extern const char HOSTNAME_OBJETIVO[];

int is_alive_sim(const char *hostname);
void numero_a_sufijo(long long num, char *sufijo);

#endif
