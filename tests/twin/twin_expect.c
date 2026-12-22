/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The transcript of a row: each line that the case prints while it runs. The
** host keeps the lines in a file, then compares them line for line with the
** section of the input in the file that TWIN_EXPECT names. The section starts
** with a line "== <input>" and ends at the next such line.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
    #include <fcntl.h>
    #include <io.h>
    #define TWIN_OPEN(path) _open(path, _O_WRONLY | _O_CREAT | _O_TRUNC \
        | _O_BINARY, 0600)
    #define TWIN_DUP _dup
    #define TWIN_DUP2 _dup2
    #define TWIN_CLOSE _close
#else
    #include <fcntl.h>
    #include <unistd.h>
    #define TWIN_OPEN(path) open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600)
    #define TWIN_DUP dup
    #define TWIN_DUP2 dup2
    #define TWIN_CLOSE close
#endif

#include "twin_host.h"

constexpr int TWIN_LINE = 4'096;

/* Sends the output to the file of the path. Gives the old output, or -1. */
int twin_capture(const char *path)
{
    int file;
    int saved;

    fflush(stdout);
    file = TWIN_OPEN(path);
    if (file < 0)
        return (-1);
    saved = TWIN_DUP(1);
    if (saved >= 0)
        (void)TWIN_DUP2(file, 1);
    (void)TWIN_CLOSE(file);
    return (saved);
}

/* Sends the output back to the old output. */
void twin_release(int saved)
{
    fflush(stdout);
    (void)TWIN_DUP2(saved, 1);
    (void)TWIN_CLOSE(saved);
}

/*
** Reads a line without its last byte \n. Gives false at the end of the file.
** Each other byte stays, so a CR is compared as any byte.
*/
static bool read_line(FILE *f, char *line)
{
    size_t len;

    if (!fgets(line, TWIN_LINE, f))
        return (false);
    len = strlen(line);
    if (len && line[len - 1] == '\n')
        line[len - 1] = '\0';
    return (true);
}

/* Moves the file past the line "== <section>". Gives false when it is not. */
static bool find_section(FILE *f, const char *section, char *line)
{
    while (read_line(f, line))
        if (!strncmp(line, "== ", 3) && !strcmp(line + 3, section))
            return (true);
    return (false);
}

/* Reads a line of the section. Gives false at its end. */
static bool section_line(FILE *f, char *line)
{
    return (read_line(f, line) && strncmp(line, "== ", 3));
}

/* Prints the lines that the case printed, after a verdict that failed. */
static void print_got(FILE *got)
{
    static char line[TWIN_LINE];

    rewind(got);
    printf("the case printed:\n");
    while (read_line(got, line))
        printf("  %s\n", line);
}

static int compare(FILE *want, FILE *got, const char *section)
{
    static char a[TWIN_LINE];
    static char b[TWIN_LINE];
    uint32_t at = 0;
    bool more_a;
    bool more_b;

    if (!find_section(want, section, a))
        return (printf("the transcript of %s is not in TWIN_EXPECT\n",
            section), 1);
    do {
        at++;
        more_a = section_line(want, a);
        more_b = read_line(got, b);
        if (more_a != more_b || (more_a && strcmp(a, b)))
            return (printf("the transcript of %s differs at line %u: want "
                "'%s', got '%s'\n", section, at, more_a ? a : "(end)",
                more_b ? b : "(end)"), 1);
    } while (more_a);
    printf("the transcript of %s matches: %u lines\n", section, at - 1);
    return (0);
}

int twin_expect(const char *expect, const char *path, const char *section)
{
    FILE *want = fopen(expect, "rb");
    FILE *got = fopen(path, "rb");
    int wrong = 1;

    if (!want || !got)
        printf("the transcript of %s cannot be read\n", section);
    else
        wrong = compare(want, got, section);
    if (got && wrong)
        print_got(got);
    if (want)
        fclose(want);
    if (got)
        fclose(got);
    return (wrong);
}
