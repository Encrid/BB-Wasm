/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The answer of the true rule of a table, kept for each row after the first.
** Each row of a table of cuts claims the same true rule, and the rule is the
** same each time: so the program runs it 1 time, and gives its answer again.
** A row of a cut, the false of a row, runs its rule each time.
*/
#ifndef TESTS_RULES_MEMO_H
    #define TESTS_RULES_MEMO_H

    #include <stdarg.h>
    #include <stdio.h>
    #include <string.h>

constexpr size_t MEMO_ROOM = 1 << 16;

typedef struct {
    char said[MEMO_ROOM];
    size_t len;
    bool keeping;
    bool kept;
    int status;
} memo_t;

static memo_t memo;

/* Writes a line, and keeps it while the true rule runs. */
[[gnu::format(printf, 1, 2)]] static inline void memo_say(const char *form,
    ...)
{
    char line[1024];
    va_list args;
    int n;

    va_start(args, form);
    n = vsnprintf(line, sizeof(line), form, args);
    va_end(args);
    fputs(line, stdout);
    if (memo.keeping && n > 0 && memo.len + (size_t)n < MEMO_ROOM) {
        memcpy(memo.said + memo.len, line, (size_t)n);
        memo.len += (size_t)n;
    }
}

/* Gives the kept answer again, or starts to keep it: true when it was kept. */
static inline bool memo_again(int *status)
{
    if (memo.kept) {
        fputs(memo.said, stdout);
        *status = memo.status;
        return (true);
    }
    memo.len = 0;
    memo.keeping = true;
    return (false);
}

static inline int memo_keep(int status)
{
    memo.said[memo.len] = 0;
    memo.keeping = false;
    memo.kept = true;
    memo.status = status;
    return (status);
}

#endif
