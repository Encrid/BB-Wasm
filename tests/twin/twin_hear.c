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
** the backend follows a lead of Bridge. Gives -1 when the text has none. The
** detail ends at the next "; ", or at the end. The rest is the text of Bridge,
** and stays as it is.
** BB-Wasm does not name a failed check, so the mask also hides which check
** failed: the sections list-16 and list-17 are the same. If BB-Wasm names the
** failed check, as BB-Native does, no failed check needs the mask.
** The argument --raw after the input turns the mask off, so a table of one
** backend can claim the whole text, as native.toml does for each check.
*/
int twin_fault_at(const char *text, int len)
{
    const char *fault = twin_fault();
    int n = (int)strlen(fault);

    for (int at = 0; at + n <= len; at++)
        if (!memcmp(text + at, fault, (size_t)n) && led(text, at))
            return (at);
    return (-1);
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
