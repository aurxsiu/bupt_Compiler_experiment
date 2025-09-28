// 目前只支持测评单文件程序，所以需要将代码都写到这个文件中。

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define AUR_MIN(x, y) ((x) < (y) ? (x) : (y))

FILE *fp = NULL;

char *cache;
// cache_end序号所在位置没有元素
int cache_end = 0;
const int CACHE_SIZE = 256;

const char *KEYWORD_LOG[] = {
    "auto",
    "double",
    "int",
    "struct",
    "break",
    "else",
    "switch",
    "case",
    "enum",
    "register",
    "typedef",
    "char",
    "union",
    "const",
    "float",
    "short",
    "unsigned",
    "continue",
    "void",
    "default",
    "goto",
    "sizeof",
    "volatile",
    "do",
    "static",
    "long",
    "extern",
    "return",
    "for",
    "signed",
    "if",
    "while"};
const int KEYWORD_SIZE = 32;
const char *OPERATOR_LOG[] = {
    "+",
    "-",
    "*",
    "/",
    "%",
    "++",
    "--",
    "==",
    "!=",
    ">",
    "<",
    ">=",
    "<=",
    "&&",
    "||",
    "!",
    "&",
    "|",
    "^",
    "~",
    "<<",
    ">>",
    "=",
    "+=",
    "-=",
    "*=",
    "/=",
    "%=",
    "<<=",
    ">>=",
    "&=",
    "^=",
    "|=",
    ".",
    "->"};
const int OPERATOR_SIZE = 35;
const char *DELIMITER_LOG[] = {
    ";",
    ",",
    ":",
    "?",
    "(",
    ")",
    "[",
    "]",
    "{",
    "}"};
const int DELIMITER_SIZE = 10;
const char *SPACE = " ";
const char *ENTER = "\n";

const char *KEYWORD = "KEYWORD";
const char *OPERATOR = "OPERATOR";
const char *DELIMITER = "DELIMITER";
const char *IDENTIFIER = "IDENTIFIER";
const char *CHARCON = "CHARCON";
const char *STRING = "STRING";
const char *NUMBER = "NUMBER";
const char *ERROR = "ERROR";

/**
 * 第9个是注释判断
 */
int last_status[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int status[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
const int status_size = 10;

/* TODO: STRING似乎没有换行现象 */

/**
 * 当读完,返回EOF,即-1
 * 不应该在主函数中调用
 */
int get_next_char()
{
    if (fp == NULL)
    {
        return EOF;
    }
    int ch = fgetc(fp);
    if (ch == EOF)
    {
        fclose(fp);
        return EOF;
    }
    return ch;
}

/**
 * 往cache添加数据,如果这是最后一次可添加,返回0,否则返回1
 */
int write_cache()
{
    for (size_t i = 0; i < CACHE_SIZE - cache_end; i++)
    {
        /* code */
        int c = get_next_char();
        if (c == -1)
        {
            cache_end += i;
            return 0;
        }
        cache[cache_end + i] = c;
    }
    cache_end = CACHE_SIZE;
    return 1;
}

/**
 * 从cache读取数据并且整理cache,也就是扔掉读了的数据
 * 实际怎么读在主函数中写
 * cache_end可能小于0
 */
void read_cache(int len)
{
    if (len == 0)
    {
        return;
    }
    memmove(cache, cache + len, CACHE_SIZE - len);
    cache_end -= len;
}

int is_letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int is_num(char c)
{
    return c >= '0' && c <= '9';
}

/**
 *不断向后拿文本,同时记录每个记号的可能性,直到没有一个可能.
 */

/**
 * 绝对不是:-1
 * 字符串扩大后可能是,但现在不是:0
 * 是,字符串扩大后可能是:1
 * 是,字符串扩大后不是:2
 */

int is_constantWord(char *str, int len, const char *constWord_log[], int log_len)
{
    int contains_num = 0;
    int equal_num = 0;
    for (size_t i = 0; i < log_len; i++)
    {
        /* code */
        const char *key_word = constWord_log[i];
        int keyWord_len = strlen(key_word);
        if (len < keyWord_len)
        {
            if (strncmp(key_word, str, len) == 0)
            { // 相同
                contains_num++;
            }
        }
        else
        {
            if (len == keyWord_len)
            {
                if (strncmp(key_word, str, len) == 0)
                {
                    equal_num++;
                }
            }
        }
    }

    if (equal_num == 0)
    {
        if (contains_num == 0)
        {
            return -1;
        }
        else
        {
            return 0;
        }
    }
    else
    {
        if (contains_num == 0)
        {
            return 2;
        }
        else
        {
            return 1;
        }
    }
}
int is_KEYWORD(char *str, int len)
{
    return is_constantWord(str, len, KEYWORD_LOG, KEYWORD_SIZE);
}
/**
 * 是标识符不代表不可能是关键字
 * -1,1
 */
int is_IDENTIFIER(char *str, int len)
{
    if (status[0] > 0)
    {
        return -1;
    }

    if (len == 0)
    {
        return -1;
    }
    char c = str[0];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_')
    {
        for (size_t i = 0; i < len; i++)
        {
            c = str[i];
            /* code */
            if (is_letter(c) || is_num(c) || c == '_')
            {
            }
            else
            {
                return -1;
            }
        }

        return 1;
    }
    else
    {
        return -1;
    }
}

int is_OPERATOR(char *str, int len)
{
    return is_constantWord(str, len, OPERATOR_LOG, OPERATOR_SIZE);
}

int is_DELIMITER(char *str, int len)
{
    return is_constantWord(str, len, DELIMITER_LOG, DELIMITER_SIZE);
}

int is_NUMBER(char *str, int len)
{
    /**
     * 0:未开始
     * 1:已经识别到了整数
     * 2:已经识别到了.
     * 3:已经识别到了小数
     * 4:已经识别到了科学(e,E)
     * 5:已经识别到了符号(-,+)
     * 6:识别整数
     */
    int status = 0;
    if (len == 0)
    {
        // TODO: 注意-1的情况
        return -1;
    }
    if (is_num(str[0]))
    {
        status = 1;
    }
    else
    {
        return -1;
    }

    char c;
    for (size_t i = 1; i < len; i++)
    {
        /* code */
        c = str[i];
        switch (status)
        {
        case 1:
            /* code */
            if (is_num(c))
            {
            }
            else
            {
                if (c == '.')
                {
                    status = 2;
                }
                else
                {
                    if (c == 'e' || c == 'E')
                    {
                        status = 4;
                    }
                    else
                    {

                        return -1;
                    }
                }
            }
            break;
        case 2:
            if (is_num(c))
            {
                status = 3;
            }
            else
            {
                return -1;
            }
            break;
        case 3:
            if (is_num(c))
            {
            }
            else
            {
                if (c == 'e' || c == 'E')
                {
                    status = 4;
                }
                else
                {
                    return -1;
                }
            }
            break;
        case 4:
            if (is_num(c))
            {
                status = 6;
            }
            else
            {
                if (c == '-' || c == '+')
                {
                    status = 5;
                }
                else
                {
                    return -1;
                }
            }
            break;
        case 5:
            if (is_num(c))
            {
                status = 6;
            }
            else
            {
                return -1;
            }
            break;
        case 6:
            if (is_num(c))
            {
            }
            else
            {
                return -1;
            }
        default:
            break;
        }
    }

    if (status == 2 || status == 4 || status == 5)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}
/**
 * 一旦检测到/*,就直接判定为1
 * 一旦检测到//,就直接判定为3
 */
int is_COMMENT(char *str, int len)
{
    if (len == 0)
    {
        return -1;
    }

    if (len == 1)
    {
        if (str[0] == '/')
        {
            return 0;
        }
        return -1;
    }

    if (len == 2)
    {
        if (str[0] == '/' && str[1] == '*')
        {
            return 1;
        }
        if (str[0] == '/' && str[1] == '/')
        {
            return 3;
        }
        return -1;
    }

    if (str[0] == '/' && str[1] == '/')
    {
        return 3;
    }

    if (str[0] == '/' && str[1] == '*')
    {
        int status = 0;
        char c;
        for (size_t i = 2; i < len; i++)
        {
            /* code */
            c = str[i];

            if (status == 0)
            {
                if (c == '*')
                {
                    status = 1;
                }
            }
            else
            {
                if (status == 1)
                {
                    if (c == '*')
                    {
                    }
                    else
                    {
                        if (c == '/')
                        {
                            status = 2;
                        }
                        else
                        {
                            status = 0;
                        }
                    }
                }
                else
                {
                    if (status == 2)
                    {
                        return -1;
                    }
                }
            }
        }
        if (status == 0 || status == 1)
        {
            return 1;
        }
        else
        {
            return 2;
        }
    }
    else
    {
        return -1;
    }
}

/**
 * 只检查@,其他有主函数判断
 */
int is_ERROR(char *str, int len)
{
    if (status[4] != -1 || status[5] != -1)
    {
        return 0;
    }
    for (size_t i = 0; i < len; i++)
    {
        if (str[i] == '@')
        {
            return 1;
        }
        /* code */
    }
    return 0;
}

int is_E3(char *str, int len)
{
    int status = 0;
    for (size_t i = 0; i < len; i++)
    {
        /* code */
        switch (status)
        {
        case 0:
            /* code */
            if (is_num(str[i]))
            {
                status = 1;
            }
            else
            {
                return -1;
            }
            break;
        case 1:
            if (is_num(str[i]))
            {
                break;
            }
            else
            {
                if (is_letter(str[i]))
                {
                    return 1;
                }
                else
                {
                    return -1;
                }
            }
            break;
        default:
            break;
        }
    }
    return 0;
}

int is_CHARCON(char *str, int len)
{
    /**
     * 0:未开始
     * 1:有'
     * 2:有\
     * 3:有字符
     * 4:有'
     * TODO: 懒得检查转义是否正确,只要转义,都算是对
     * TODO: 特殊情况,如'',视作未闭合,status=3
     */
    int status = 0;
    if (str[0] == '\'')
    {
        status = 1;
    }
    else
    {
        return -1;
    }

    char c;
    for (size_t i = 1; i < len; i++)
    {
        /* code */
        c = str[i];
        switch (status)
        {
        case 1:
            /* code */

            if (c == '\\')
            {
                status = 2;
            }
            else
            {
                status = 3;
            }
            break;
        case 2:
            status = 3;
            break;
        case 3:
            if (c == '\'')
            {
                status = 4;
            }
            else
            {
                // return -1;
            }
            break;
        case 4:
            return -1;

        default:
            break;
        }
    }

    if (status == 4)
    {
        return 2;
    }
    else
    {
        return 0;
    }
}

int is_STRING(char *str, int len)
{
    if (len == 0)
    {
        return -1;
    }

    int status;
    if (str[0] == '"')
    {
        status = 1;
    }
    else
    {
        return -1;
    }

    char c;
    for (size_t i = 1; i < len; i++)
    {
        c = str[i];
        switch (status)
        {
        case 1:
            /* code */
            if (c == '"')
            {
                status = 2;
            }
            else
            {
                if (c == '\\')
                {
                    status = 3;
                }
            }
            break;
        case 2:
            return -1;
        case 3:
            status = 1;
            break;
        default:
            break;
        }
    }

    if (status == 1)
    {
        return 0;
    }
    else
    {
        return 2;
    }
}
/**
 * 如果是
 * */
int is_num_letter(char *str, int len)
{
    if (is_num(str[0]))
    {
        for (size_t i = 1; i < len; i++)
        {
            if (is_num(str[i]))
            {
                continue;
            }
            else
            {
                if (is_letter(str[i]))
                {
                    return 1;
                }
            }
        }
        return -1;
    }
    else
    {
        return -1;
    }
}

int line_num = 0;
int mark_num[] = {0, 0, 0, 0, 0, 0, 0};
int error_num = 0;
void print_result()
{
    printf("%d\n", line_num);
    for (size_t i = 0; i < 6; i++)
    {
        /* code */
        printf("%d ", mark_num[i]);
    }
    printf("%d\n", mark_num[6]);
    printf("%d", error_num);
}

void print_mark(int kind, char *str, int len)
{

    printf("%d <", line_num + 1);
    switch (kind)
    {
    case 0:
        /* code */
        printf("KEYWORD");
        break;
    case 1:
        printf("IDENTIFIER");
        break;
    case 2:
        printf("OPERATOR");
        break;
    case 3:
        printf("DELIMITER");
        break;
    case 4:
        printf("CHARCON");
        break;
    case 5:
        printf("STRING");
        break;
    case 6:
        printf("NUMBER");
        break;
    case 7:
        printf("ERROR");
        break;
    default:
        break;
    }
    printf(",%.*s>\n", len, str);
}

int main(int argc, char *argv[])
{
    cache = (char *)malloc(CACHE_SIZE * sizeof(char));

    // char *file_name = argv[1]; // 该字符串变量为识别的C语言程序文件名
    char *file_name = "D:\\test.txt";
    fp = fopen(file_name, "r");

    /*程序每次运行只需要考虑识别一个C语言程序;
      需要使用读取文件的操作,可以在自己的本地环境里创建样例文件进行测试；
      在自己的IDE里测试时可以将file_name赋其他的值，
      但注意，最终测评时由平台提供的main参数来传入文件名*/

    int write_result = 1;
    while (1)
    {
        /* code */
        if (write_result)
        {
            write_result = write_cache();
        }
        else
        {
            if (cache_end == 0)
            {
                line_num++;
                print_result();
                return 0;
            }
        }

        int index = 0; /* 将要读取的位置 */
        while (1)
        {

            if (cache[index] == ' ' || cache[index] == '\n' || cache[index] == '\t')
            {
                if (cache[index] == '\n')
                {
                    line_num++;
                }
                index++;
            }
            else
            {
                break;
            }
        }
        read_cache(index);
        index = 0;

        int str_len = index + 1;
        int old_str_len;

        while (1)
        {

            status[0] = is_KEYWORD(cache, str_len);
            status[1] = is_IDENTIFIER(cache, str_len);
            status[2] = is_OPERATOR(cache, str_len);
            status[3] = is_DELIMITER(cache, str_len);
            status[4] = is_CHARCON(cache, str_len);
            status[5] = is_STRING(cache, str_len);
            status[6] = is_NUMBER(cache, str_len);
            status[7] = is_ERROR(cache, str_len);
            status[8] = is_COMMENT(cache, str_len);
            status[9] = is_E3(cache, str_len);

            if (status[7] == 1)
            {
                error_num++;

                for (size_t i = 0; i < 7; i++)
                {
                    if (last_status[i] > 0)
                    {
                        print_mark(i, cache, old_str_len);
                        mark_num[i]++;
                        break;
                    }
                    /* code */
                }
                char *a = (char *)malloc(2 * sizeof(char));
                a[0] = '@';
                print_mark(7, a, 1);
                read_cache(str_len);

                // while (1)
                // {
                //     index++;
                //     if (index == cache_end)
                //     {
                //         print_mark(7, cache, index);
                //         line_num++;
                //         print_result();
                //         return 0;
                //     }
                //     if (cache[index] == ' ' || cache[index] == '\t')
                //     {
                //         print_mark(7, cache, index);
                //         read_cache(index + 1);

                //         break;
                //     }
                //     else
                //     {
                //         if (cache[index] == '\n')
                //         {
                //             print_mark(7, cache, index);
                //             line_num++;
                //             index++;
                //             read_cache(index);
                //             break;
                //         }
                //     }
                // }
                break;
            }

            if (status[8] != -1 && status[8] != 0)
            {
                if (status[8] == 3)
                {
                    while (1)
                    {
                        index++;
                        if (index == cache_end)
                        {
                            line_num++;
                            print_result();
                            return 0;
                        }

                        if (cache[index] == '\n')
                        {
                            line_num++;
                            index++;
                            read_cache(index);
                            break;
                        }
                    }
                }
                else
                { // status为1,不可能第一次判定就为2
                    while (1)
                    {
                        index++;
                        str_len++;
                        if (cache[index] == '\n')
                        {
                            line_num++;
                        }
                        else
                        {
                            status[8] = is_COMMENT(cache, str_len);
                            if (status[8] == 2)
                            {
                                read_cache(index + 1);
                                break;
                            }
                        }
                    }
                }
                break;
            }

            // /* TODO: 我认为只会出现OnlyMatch,不会出现多个OnlyMatch然后index++就一个都没了 */
            // int only_match = 1;
            // int only_match_index;
            // for (size_t i = 0; i < 7; i++)
            // {
            //     /* code */
            //     if (status[i] != -1)
            //     {
            //         if (only_match == 0)
            //         {
            //             only_match = 1;
            //             only_match_index = i;
            //         }
            //         else
            //         {
            //             only_match = 2;
            //         }
            //     }
            // }
            // if (only_match == 1)
            // {
            //     print_mark(only_match_index, cache, str_len);
            //     mark_num[only_match_index]++;
            //     read_cache(str_len);
            //     break;
            // }

            int no_match = 1;
            for (size_t i = 0; i < 7; i++)
            {
                /* code */
                if (status[i] != -1)
                {
                    no_match = 0;
                    break;
                }
            }
            if (no_match == 1)
            {
                // TODO: is_num_letter需要修改
                if (is_num_letter(cache, str_len) == 1)
                {
                    int is_num_letter_result = 1;
                    index++;
                    while (1)
                    {
                        /* code */
                        if (index != cache_end)
                        {
                            char c = cache[index];
                            if (is_letter(cache[index]))
                            {
                                continue;
                            }
                            else
                            {
                                if (c == ' ' || c == '\t' || c == '\n' || c == '+' || c == '-' || c == '*' || c == '/' || c == '>' || c == '<' || c == '!' || c == '%' || c == '^' || c == '|' || c == '~' || c == '=')
                                {
                                    print_mark(7, cache, index);
                                    error_num++;
                                    read_cache(index);
                                    break;
                                }
                                else
                                {
                                    is_num_letter_result = 0;
                                    break;
                                }
                            }
                        }
                        else
                        {
                            is_num_letter_result = 0;
                            break;
                        }
                    }
                    if (is_num_letter_result == 1)
                    {
                        break;
                    }
                }
                for (size_t i = 0; i < 7; i++)
                {
                    /* code */
                    if (last_status[i] > 0)
                    {
                        print_mark(i, cache, old_str_len);
                        mark_num[i]++;
                        read_cache(old_str_len);
                        break;
                    }
                }
                break;
            }
            else
            {
                index++;
                if (cache[index] == '\n')
                {
                    int success = 0;
                    int zero_index;
                    for (size_t i = 0; i < 7; i++)
                    {
                        if (status[i] > 0)
                        {
                            print_mark(i, cache, str_len);
                            mark_num[i]++;
                            read_cache(str_len);
                            success = 1;
                            break;
                        }
                        if (status[i] == 0)
                        {
                            zero_index = i;
                        }
                        /* code */
                    }
                    if (success == 0)
                    {
                        if (zero_index == 4 || zero_index == 5)
                        {
                            print_mark(7, cache, str_len);
                            error_num++;
                            read_cache(str_len);
                        }
                    }
                    break;
                }
                for (size_t i = 0; i < 7; i++)
                {
                    /* code */
                    if (status[i] > 0)
                    {
                        memmove(last_status, status, 7 * sizeof(int));
                        old_str_len = str_len;
                        break;
                    }
                }
                str_len++;
            }
        }
    }

    return 0;
}
