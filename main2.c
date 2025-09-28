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
int last_status[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int status[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
const int status_size = 11;
int last_len;

int line_num = 0;
int mark_num[] = {0, 0, 0, 0, 0, 0, 0};
int error_num = 0;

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
            cache_end += i + 1;
            cache[cache_end - 1] = '\n';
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
    for (size_t i = 0; i < len; i++)
    {
        if (cache[i] == '\n')
        {
            line_num++;
        }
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

int is_spliter(char c)
{
    return c == ' ' || c == '\n' || c == '\t';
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
 * -1,1
 */
int is_IDENTIFIER(char *str, int len)
{
    // 是关键字就不可能是标识符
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
            if (c == '@')
            {
                return -1;
            }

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
            return 0;
        }
        if (str[0] == '/' && str[1] == '/')
        {
            return 1;
        }
        return -1;
    }

    if (str[0] == '/' && str[1] == '/')
    {
        int index = 2;
        while (1)
        {
            if (index == len)
            {
                return 1;
            }

            if (str[index] == '\n')
            {
                if (index == len - 1)
                {
                    return 2;
                }
                else
                {
                    if (index < len - 1)
                    {
                        return -1;
                    } // 不可能
                }
            }

            index++;
        }
    }

    if (str[0] == '/' && str[1] == '*')
    {
        int index = 1;
        while (1)
        {
            index++;
            if (index == len)
            {
                return 0;
            }

            if (str[index] == '*')
            {
                if (index == len - 1)
                {
                    return 0;
                }
                else
                {
                    if (str[index + 1] == '/')
                    {
                        if (index == len - 2)
                        {
                            return 2;
                        }
                        else
                        {
                            return -1;
                        }
                    }
                    else
                    {
                        continue;
                    }
                }
            }
        }
    }
    else
    {
        return -1;
    }
}

/**
 * 只检查@
 */
int is_ERROR(char *str, int len)
{
    /* if (status[4] != -1 || status[5] != -1)
    {
        return 0;
    }
    for (size_t i = 0; i < len; i++)
    {
        if (str[i] == '@')
        {
            return 1;
        }

        if (is_spliter(str[i]))
        {
            return -1;
        }
    }
    return 0; */

    if (len == 1 && str[0] == '@')
    {
        return 2;
    }
    else
    {
        return -1;
    }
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
        if (c == '\n')
        {
            return -1;
        }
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
                else
                {
                    if (c == '\n')
                    {
                        return -1;
                    }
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

int is_E2(char *str, int len)
{
    if (str[0] == '\'' || str[0] == '\"')
    {
        if (str[len - 1] == '\n')
        {
            int index = 0;
            while (1)
            {
                index++;
                if (index == len)
                {
                    break;
                }
                if (str[index] == '\\')
                {
                    index++;
                }
                else
                {
                    if ((str[index] == '\'' && str[0] == '\'') || (str[index] == '\"' && str[0] == '\"'))
                    {
                        return -1;
                    }
                    else
                    {
                        if (str[index] == '\n')
                        {
                            return 2;
                        }
                    }
                }
            }
            return 0;
        }
        else
        {
            return -1;
        }
    }
    else
    {
        return -1;
    }
}

int is_E3(char *str, int len)
{
    int num_num = 0;
    int index = 0;

    if (is_NUMBER(str, len) > 0)
    {
        return -1;
    }

    if (is_num(str[index]))
    {
        while (1)
        {
            /* code */
            index++;
            if (index == len)
            {
                return 0;
            }
            if (is_num(str[index]) == 0)
            {
                break;
            }
        }

        if (is_IDENTIFIER(str + index, len - index) > 0)
        {
            return 1;
        }
        else
        {
            if (is_KEYWORD(str + index, len - index) > 0)
            {
                return 1;
            }
            else
            {
                return -1;
            }
        }
    }
    else
    {
        return -1;
    }
}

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

    if (kind == 8)
    {
        return;
    }

    printf("%d <", line_num + 1);
    switch (kind)
    {
    case 0:
        /* code */
        printf("KEYWORD");
        mark_num[0]++;
        break;
    case 1:
        printf("IDENTIFIER");
        mark_num[1]++;
        break;
    case 2:
        mark_num[2]++;
        printf("OPERATOR");
        break;
    case 3:
        mark_num[3]++;
        printf("DELIMITER");
        break;
    case 4:
        mark_num[4]++;
        printf("CHARCON");
        break;
    case 5:
        mark_num[5]++;
        printf("STRING");
        break;
    case 6:
        mark_num[6]++;
        printf("NUMBER");
        break;
    case 7:
    case 9:
    case 10:
        error_num++;
        printf("ERROR");
        break;
    default:
        break;
    }

    if (kind == 10)
    {
        len -= 1;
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
                print_result();
                return 0;
            }
        }

        int index = 0; /* 将要读取的位置 */
        // 去除空格等字符
        while (1)
        {
            if (index == cache_end)
            {
                break;
            }
            if (cache[index] == ' ' || cache[index] == '\n' || cache[index] == '\t')
            {
                index++;
            }
            else
            {
                break;
            }
        }
        read_cache(index);

        if (cache_end == 0)
        {
            continue;
        }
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
            status[10] = is_E2(cache, str_len);

            int status_status = -1;
            for (size_t i = 0; i < status_size; i++)
            {
                /* code */
                if (status[i] > 0)
                {
                    memcpy(last_status, status, status_size * sizeof(int));
                    status_status = 1;
                    last_len = str_len;
                    break;
                }

                if (status[i] > -1)
                {
                    status_status = 0;
                }
            }

            if (status_status == 1)
            {
                str_len++;
            }
            else
            {
                if (status_status == 0)
                {
                    str_len++;
                }
                else
                {
                    for (size_t i = 0; i < status_size; i++)
                    {
                        /* code */
                        if (last_status[i] > 0)
                        {
                            print_mark(i, cache, last_len);
                            break;
                        }
                    }
                    read_cache(last_len);
                    break;
                }
            }
        }
    }

    return 0;
}
