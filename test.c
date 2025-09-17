#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(int argc, char const *argv[])
{
    /* code */

    const char *s1 = "abe";
    const char *s2 = "abcxyz";

    // 比较前 3 个字符
    if (strncmp(s1, s2, 3) == 0)
    {
        printf("前 3 个字符相同\n");
    }
    else
    {
        printf("前 3 个字符不同\n");
    }

    return 0;

    return 0;
}
