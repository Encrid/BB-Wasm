/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The rules of the backend: one table of rows for each rule.
** Usage: wasm-backend-rules <seeds>, then 1 row a line on the input:
**   <rule> <backend>
** The rule is refuse, memories, host, stores, effect or copy. The backend is
** bridge_wasm, the cut build bridge_wasm_cut, or the name of a cut that the
** cut build chooses by its setting cut: tests/rules/cut_backend.h. Each row
** of a cut must fail by the claim of its rule. The rule on bridge_wasm runs 1
** time, and each later row of it gives the same answer again:
** tests/rules/memo.h.
** For each seed, the rule makes its seeded inputs, and counts each kind that
** it must reach. A kind that no seed reaches fails the run. The first seed
** that fails stops the run, so the row of a cut ends soon.
*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "cut_backend.h"
#include "memo.h"
#include "rows.h"
#include "rule.h"

static const rule_kind_t *const RULE_KINDS[] = {
    &RULE_REFUSE, &RULE_MEMORIES, &RULE_HOST, &RULE_STORES, &RULE_EFFECT,
    &RULE_COPY
};

constexpr size_t RULE_KIND_COUNT = sizeof(RULE_KINDS) / sizeof(*RULE_KINDS);

static const char *rule_seeds;

void rule_say(const char *form, ...)
{
    char line[1024];
    va_list args;

    va_start(args, form);
    vsnprintf(line, sizeof(line), form, args);
    va_end(args);
    memo_say("%s", line);
}

static const rule_kind_t *find_kind(const char *name)
{
    for (size_t k = 0; k < RULE_KIND_COUNT; k++) {
        if (!strcmp(RULE_KINDS[k]->name, name))
            return (RULE_KINDS[k]);
    }
    return (nullptr);
}

static int say_reach(const rule_t *r, const rule_kind_t *kind)
{
    int missed = 0;

    rule_say("reach:");
    for (int k = 0; k < kind->reach_count; k++)
        rule_say(" %s %u", kind->reach[k], r->reach[k]);
    rule_say("\n");
    for (int k = 0; k < kind->reach_count; k++) {
        if (!r->reach[k]) {
            rule_say("the seeds did not reach %s\n", kind->reach[k]);
            missed = 1;
        }
    }
    return (missed);
}

static int run_seeds(rule_t *r, const rule_kind_t *kind, FILE *f)
{
    int fail = 0;
    int missed;

    if (kind->start && kind->start(r))
        return (rule_say("%s: the rule cannot start\n", kind->title), 1);
    while (!fail && fscanf(f, "%llu", &r->seed) == 1) {
        r->x = r->seed * 2'685'821'657'736'338'717ull + 1;
        fail += kind->seed(r);
        r->position++;
    }
    if (kind->stop)
        kind->stop(r);
    missed = say_reach(r, kind);
    rule_say("%s: %d seeds, %d fail\n", kind->title, r->position, fail);
    return (fail || missed || !r->position);
}

static int run_rule(const rule_kind_t *kind, const char *backend)
{
    static rule_t r;
    char path[1024];
    backend_err_t err = {};
    FILE *f = fopen(rule_seeds, "r");
    int failed;

    r = (rule_t){ .cut = cut_of(backend) };
    snprintf(path, sizeof(path), "%s/%s%s", BACKEND_DIR, cut_build(backend),
        BACKEND_SUFFIX);
    if (!f)
        return (rule_say("cannot read the seeds %s\n", rule_seeds), 1);
    r.lib = backend_open(path, &r.api, &err);
    if (!r.lib) {
        fclose(f);
        return (rule_say("backend %s: %s\n", path, err.text), 1);
    }
    failed = run_seeds(&r, kind, f);
    backend_close(r.lib);
    fclose(f);
    return (failed);
}

static int run(int count, char **words)
{
    const rule_kind_t *kind = count == 3 ? find_kind(words[1]) : nullptr;
    bool clean = kind && !strcmp(words[2], "bridge_wasm");
    int status;

    if (!kind)
        return (rule_say("usage: <rule> <backend>, and the rule is refuse, "
            "memories, host, stores, effect or copy\n"), 2);
    if (clean && memo_again(&status))
        return (status);
    status = run_rule(kind, words[2]);
    return (clean ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc != 2)
        return (printf("usage: wasm-backend-rules <seeds>\n"), 2);
    rule_seeds = argv[1];
    return (rows_run(run));
}
