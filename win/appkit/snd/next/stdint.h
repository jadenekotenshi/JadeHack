/* stdint.h -- the few types the decoders need, for NeXT's compilers, which
   have no such header.  Only found by the files of win/appkit/snd there. */
#ifndef AK_STDINT_H
#define AK_STDINT_H
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef long long int64_t;
typedef unsigned long long uint64_t;
typedef unsigned long uintptr_t;
#endif
