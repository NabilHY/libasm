#include <stddef.h>
#include <stdio.h>

size_t ft_strlen(const char *str);

int exist(char *str, char c) {
  if (c == ' ' || (c >= 9 && c <= 13) 
    || c == '+' || c == '-')
    return 1;
  int i = 0;
  while (str[i] != '\0'){
    if (c == str[i])
      return 1;
    i++; 
  }
  return 0;
}

int ibase(char c, char *base) {
    int i = 0;

    while (base[i]) {
      if (base[i] == c)
        return i;
      i++;
    }
    return -1;
}

char *sign_proc(char *str, int *sign)
{
    *sign = 1;

    while (*str == ' ' || (*str >= 9 && *str <= 13))
        str++;

    while (*str == '+' || *str == '-') {
        if (*str == '-')
            *sign = -(*sign);
        str++;
    }

    return str;
}

int ft_atoi_base(char *str, char *base); //   int lbase = ft_strlen(base);
//   int result = 0;
//   int dup;
//   if (lbase < 2)
//     return 0;
//   int i = 0;
//   while (i < lbase) {
//     dup = exist(base + i + 1, base[i]);
//     if (dup)
//       return 0;
//     i++;
//   } 
//   int base_index = 0; 
//
//   int s;
//
//   str = sign_proc(str, &s);
//
//   i = 0;
//   while (str[i]) {
//     base_index = ibase(str[i], base);
//     if (base_index < 0)
//       break;
//     result = result * lbase + base_index;
//     i++;
//   }
//   return (result * s);
// }

int main(int ac, char **av) {
  if (ac != 3)
    return 0;
  printf("%d\n", ft_atoi_base(av[1], av[2]));
}
