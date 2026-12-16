#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>

size_t ft_strlen(const char *str);
char *ft_strcpy(char *restrict dst, const char *restrict src);
int ft_strcmp(const char *s1, const char *s2);
ssize_t ft_write(int fd, const void *buf, size_t count);
ssize_t ft_read(int fd, const void *buf, size_t count);
char *ft_strdup(const char *s);
void *ft_calloc(size_t n, size_t size);

typedef struct s_list {
  void *data;
} t_list;

//int main(int ac, char **av)
//{
//    if (ac != 4) { return 1; }
//
//    printf("ft_strlen: %zu\n", ft_strlen(av[1]));
//    printf("strlen:    %zu\n", strlen(av[1]));
//
//    const char *ft_dest =  ft_strcpy(malloc(ft_strlen(av[1]) + 1), av[1]);
//    const char *dest =  strcpy(malloc(strlen(av[1]) + 1), av[1]);
//
//    printf("strcpy:    %p %s\n", dest, dest);
//    printf("ft_strcpy:    %p %s\n", ft_dest, ft_dest);
//
//    free((void *)ft_dest);
//    free((void *)dest);
//
//    printf("strcmp: %d\n", strcmp(av[1], av[2]));
//    printf("ft_strcmp: %d\n", ft_strcmp(av[1], av[2]));
//  
//    ssize_t bytes;
//    printf("=== write ===\n");
//    bytes = write(1, av[1], strlen(av[1]));
//    printf("\nraw write result: %zd\n", bytes);
//    fprintf(stderr, "Error %d: %s\n", errno, strerror(errno));
//    printf("\n=== ft_write ===\n");
//    bytes = ft_write(1, av[1], ft_strlen(av[1]));
//    printf("\nraw ft_write result: %zd\n", bytes);
//    fprintf(stderr, "Error %d: %s\n", errno, strerror(errno));
//    printf("\n=======\n");
//
////    int fd = open(av[3], O_RDWR | O_TRUNC | O_CREAT, 0644);
//    int fd = -1;
//
//    int bytes_wr = ft_write(fd, av[1], strlen(av[1]));
//    printf("bytes written to %s: %d\n", av[3], bytes_wr);
//    lseek(fd, 0, SEEK_SET);
//
//    char file_str[100];
//    memset(file_str, 0, sizeof(file_str)); 
//
//
//    printf("=== read ===\n");
//    ssize_t bytes_read  = read(fd, file_str, ft_strlen(av[1]));
//    fprintf(stderr, "Error %d: %s\n", errno, strerror(errno));
//    printf("string read from %s: %s\n", av[3] , file_str);
//    printf("Return (read): %zd\n", bytes_read);
//    memset(file_str, 0, sizeof(file_str)); 
//    lseek(fd, 0, SEEK_SET);
//
//    printf("=== ft_read ===\n");
//    bytes_read  = ft_read(fd, file_str, ft_strlen(av[1]));
//    fprintf(stderr, "Error %d: %s\n", errno, strerror(errno));
//    printf("string read from %s: %s\n", av[3] , file_str);
//    printf("Return (ft_read): %zd\n", bytes_read);
//
//    close(fd);
//    char *new = strdup(av[1]);
//    printf("strdup created string: %s\n", new);
//    free(new);
//
//    new = ft_strdup(av[1]);
//    printf("ft_strdup created string: %s\n", new);
//    free(new);
//  
//    // unlink(av[3]);
//    return 0;
//}

// calloc
// int main(void) {
//     errno = 0;
//
//     // multiplication overflow
//     size_t nmemb = SIZE_MAX;
//     size_t size = 3;
//     // allocation failure
//     // size_t nmemb = 1;
//     // size_t size = SIZE_MAX;
//     // allocating zero bytes
//     // size_t nmemb = 0;
//     // size_t size = 100;
//
//     // size_t nmemb = 5;
//     // size_t size = 4;
//
//     void *ptr = calloc(nmemb, size);
//
//     printf("calloc:\n");
//     printf("Pointer: %p\n", ptr);
//     printf("errno: %d (%s)\n", errno, strerror(errno));
//
//     errno = 0;
//     ptr = ft_calloc(nmemb, size);
//
//     printf("ft_calloc:\n");
//     printf("Pointer: %p\n", ptr);
//     printf("errno: %d (%s)\n", errno, strerror(errno));
//
//     //free(ptr);
//     return 0;
// }
