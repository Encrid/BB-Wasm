/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "twin_host.h"

/*
** Gives true when the text before at is a lead of Bridge to the detail of a
** backend: "failed: ", or "its <call> " as in "its shutdown ".
*/
static bool led(const char *text, int at)
{
    static const char failed[] = "failed: ";
    int f = (int)sizeof(failed) - 1;
    int word = at - 1;

    if (at >= f && !memcmp(text + at - f, failed, (size_t)f))
        return (true);
    if (word < 1 || text[word] != ' ')
        return (false);
    while (word > 0 && text[word - 1] >= 'a' && text[word - 1] <= 'z')
        word--;
    return (word >= 4 && word < at - 1 && !memcmp(text + word - 4, "its ", 4));
}

/*
** Gives where the detail of a backend fault starts: where the fault text of
** the backend follows a lead of Bridge. Gives -1 when the text has none, or
** when the backend has no fault text, so a failed check is never masked. The
** detail ends at the next "; ", or at the end. The rest is the text of Bridge,
** and stays as it is.
** A failed check is not a fault of the backend: each backend names it with the
** text of include/bridge_check.h, so a section shows which check failed.
** The argument --raw after the input turns the mask off, so a table of one
** backend can claim the whole text of a fault.
*/
int twin_fault_at(const char *text, int len)
{
    const char *fault = twin_fault();
    int n = (int)strlen(fault);

    if (!n)
        return (-1);
    for (int at = 0; at + n <= len; at++)
        if (!memcmp(text + at, fault, (size_t)n) && led(text, at))
            return (at);
    return (-1);
}

/*
** Gives true when the text tells of a fault of the module: a failed check,
** which each backend names in the same words, or a fault of the backend.
*/
bool twin_failed(const char *text, int len)
{
    static const char check[] = "failed: the module failed a check: ";
    int n = (int)sizeof(check) - 1;

    for (int at = 0; at + n <= len; at++)
        if (!memcmp(text + at, check, (size_t)n))
            return (true);
    return (twin_fault_at(text, len) >= 0);
}

/* Gives where the detail of a backend fault that starts at at ends. */
static int detail_end(const char *text, int len, int at)
{
    while (at + 1 < len && (text[at] != ';' || text[at + 1] != ' '))
        at++;
    return (at + 1 < len ? at : len);
}

void twin_hear(void *ud, const bridge_record_t *r)
{
    const twin_t *h = ud;
    const char *identity = r->identity ? r->identity : "-";
    const char *system = r->system ? r->system : "-";
    int len = (int)r->len;
    int at = h->raw ? -1 : twin_fault_at(r->text, len);
    int end = at < 0 ? len : detail_end(r->text, len, at);

    printf("record[%d] %s/%s: %.*s%s%.*s %u %u\n", r->level, identity, system,
        at < 0 ? len : at, r->text, at < 0 ? "" : "fault", len - end,
        r->text + end, r->arg[0], r->arg[1]);
}

void twin_set(twin_t *h)
{
    h->sink = twin_hear;
    h->ud = h;
}
