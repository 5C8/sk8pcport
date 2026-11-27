/* LibTomCrypt, modular cryptographic library -- Tom St Denis
 *
 * LibTomCrypt is a library that provides various cryptographic
 * algorithms in a highly modular and flexible manner.
 *
 * The library is free for all purposes without any express
 * guarantee it works.
 *
 * Tom St Denis, tomstdenis@iahu.ca, http://libtomcrypt.org
 */
#include "mycrypt.h"
#include <signal.h>

#if (ARGTYPE == 0)
void crypt_argchk(char *v, char *s, int d)
{
#if 0	/* Skate: no stderr output */
 fprintf(stderr, "_ARGCHK '%s' failure on line %d of file %s\n",
         v, d, s);
#endif	/* Skate */
 (void)raise(SIGABRT);
}
#endif
