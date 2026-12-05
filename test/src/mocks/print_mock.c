#undef ft_output_flush

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include "libft.h"
#include "mocks.h"

#define BUFFER_COUNT 256
#define PRINT_BUFFER_SIZE 2048

static char printing_buffer[BUFFER_COUNT][PRINT_BUFFER_SIZE];

static int flush_result;

void fail_output_flush(void)
{
    flush_result = -1;
}

int output_flush_mock(void)
{
    return flush_result < 0 ? flush_result : ft_output_flush();
}

static void print_error(const char *expected, const char *actual, const int fd)
{
    long written = 0;
    const char *fd_channel = fd == STDOUT_FILENO ? "STDOUT" : "STDERR";

    written += write(STDERR_FILENO, "\n|-* ", 5);
    written += write(STDERR_FILENO, fd_channel, ft_strlen(fd_channel));
    written += write(STDERR_FILENO, " Failed *-|\n\nExpected:\n-----\n", 29);
    written += write(STDERR_FILENO, expected, ft_strlen(expected));
    written += write(STDERR_FILENO, "-----\n\nActual:\n-----\n", 21);
    written += write(STDERR_FILENO, actual, ft_strlen(actual));
    written += write(STDERR_FILENO, "-----\n\n|-------------------|\n\n", 30);

    (void) written;
}

int printf_mock(const char *str, ...)
{
    char temp_buffer[PRINT_BUFFER_SIZE];
    va_list args;

    va_start(args, str);
    const int written_length = vsnprintf(temp_buffer, PRINT_BUFFER_SIZE, str, args);
    va_end(args);

    const int printing_buffer_length = (int) ft_strlen(printing_buffer[STDOUT_FILENO]);
    ft_strlcat(printing_buffer[STDOUT_FILENO], temp_buffer, printing_buffer_length + written_length + 1);

    return printing_buffer_length + written_length;
}

int fprintf_mock(const int fd, const char *str, ...)
{
    char temp_buffer[PRINT_BUFFER_SIZE];
    va_list args;

    va_start(args, str);
    const int written_length = vsnprintf(temp_buffer, PRINT_BUFFER_SIZE, str, args);
    va_end(args);

    const int printing_buffer_length = (int) ft_strlen(printing_buffer[fd]);
    ft_strlcat(printing_buffer[fd], temp_buffer, printing_buffer_length + written_length + 1);

    return printing_buffer_length + written_length;
}

int output_contains(const char *text)
{
    return strstr(printing_buffer[STDOUT_FILENO], text) != NULL;
}

int verify_that_the_output_printed_is(const char *str, ...)
{
    char expected[PRINT_BUFFER_SIZE];
    va_list args;

    va_start(args, str);
    vsnprintf(expected, PRINT_BUFFER_SIZE, str, args);
    va_end(args);

    const int strings_are_equal = ft_are_string_equals(printing_buffer[STDOUT_FILENO], expected);

    if (!strings_are_equal)
        print_error(expected, printing_buffer[STDOUT_FILENO], STDOUT_FILENO);

    return strings_are_equal;
}

int verify_that_the_error_printed_is(const char *str, ...)
{
    char expected[PRINT_BUFFER_SIZE];
    va_list args;

    va_start(args, str);
    vsnprintf(expected, PRINT_BUFFER_SIZE, str, args);
    va_end(args);

    const int strings_are_equal = ft_are_string_equals(printing_buffer[STDERR_FILENO], expected);

    if (!strings_are_equal)
        print_error(expected, printing_buffer[STDERR_FILENO], STDERR_FILENO);

    return strings_are_equal;
}

int verify_that_no_output_was_printed(void)
{
    return verify_that_the_output_printed_is("");
}

int verify_that_no_error_was_printed(void)
{
    return verify_that_the_error_printed_is("");
}

void reset_printing_buffer(void)
{
    flush_result = 0;
    for (unsigned int i = 0; i < BUFFER_COUNT; i++)
    {
        for (unsigned int j = 0; j < PRINT_BUFFER_SIZE; j++)
        {
            printing_buffer[i][j] = '\0';
        }
    }
}
