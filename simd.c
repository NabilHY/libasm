//
#include <emmintrin.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "libasm.h"

// void *ft_simd_memchr(const void *s, int c, size_t n)
// {
//     if (!s || n < 16)
//         return NULL;
//
//     // Load 16 bytes into an SSE2 vector.
//     __m128i data = _mm_loadu_si128((const __m128i *)s);
//
//     // insintric create xmm vector containing extended packed int 8
//     __m128i target = _mm_set1_epi8((char) c);
//     __m128i result = _mm_cmpeq_epi8(data, target);
//
//     // Make a copy in ordinary memory so we can print it.
//     unsigned char bytes[16];
//     _mm_storeu_si128((__m128i *)bytes, data);
//
//     printf("Source address: %p\n", s);
//
//     printf("Vector bytes (hex): ");
//     for (int i = 0; i < 16; i++)
//         printf("%02X ", bytes[i]);
//
//     printf("\nVector characters: ");
//     for (int i = 0; i < 16; i++)
//         printf("%c ", isprint(bytes[i]) ? bytes[i] : '.');
//
//     printf("\nSearch target: %d (0x%02X)\n",
//            c, (unsigned char)c);
//
//     printf("\n=========\n");
//
//
//     unsigned char matches[16];
//
//     _mm_storeu_si128((__m128i *)matches, result);
//
//     for (int i = 0; i < 16; i++)
//         printf("%02X ", matches[i]);
//
//     printf("\n");
//
//     printf("============\n");
//
//     int mask  = _mm_movemask_epi8(result);
//
//     // printf("Match mask: 0x%08X\n", mask);
//
//         if (mask) {
//           int index = __builtin_ctz((unsigned int)mask);
//           return (void *)((const unsigned char *)s + index);
//     }
//
//     return NULL; // Searching not implemented yet.
// }


void *ft_simd_memchr(const void *s, int c, size_t n); //{
  // if (!s)
    // return NULL;

  // const unsigned char *ptr = s;
  //
  // size_t chunks = n / 16;
  // size_t remaining = n % 16;
  //
  // __m128i data;
  // __m128i result;
  // __m128i target = _mm_set1_epi8((char) c);
  //
  // int mask, index = 0;
  // size_t offset = 0;

  // while (chunks) {
  //   data = _mm_loadu_si128((const __m128i *)(ptr + offset));
  //   result = _mm_cmpeq_epi8(data, target);
  //   mask = _mm_movemask_epi8(result);
  //   if (mask) {
  //     index = __builtin_ctz((unsigned int)mask);
  //     return (void *)(ptr + index + offset);
  //   }
  //   offset += 16;
  //   chunks--;
  // }
//   while (remaining > 0) {
//       if (ptr[offset] == (unsigned char)c)
//           return (void *)(ptr + offset);
//
//       offset++;
//       remaining--;
//   }
//   return NULL;
// }

int main(int ac, char **av)
{
    if (ac != 4)
        return 1;

    int target = atoi(av[2]);
    int requested = atoi(av[3]);

    const char *res = ft_simd_memchr(av[1], target, (size_t)requested);
    printf("%s\n", res ? res : "(null)");
    return 0;
}

