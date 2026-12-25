/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The main of a rule program that links the sources of the backend. Its cut
** build takes the name of a cut as its first argument, chooses it, and runs
** the program on the other arguments: tests/cuts/wasm_cut.c. The clean build
** takes no cut. A name that is no cut stops the run with its text.
*/
#ifndef TESTS_RULES_CUT_MAIN_H
    #define TESTS_RULES_CUT_MAIN_H

    #include <stdio.h>

    #ifdef TEST_BUILD
int wasm_cut_pick(const char *name, char *text, size_t room);
    #endif

static inline int cut_main(int argc, char **argv, int (*run)(int, char **))
{
    #ifdef TEST_BUILD
    char text[160];

    if (argc < 2) {
        printf("give the name of a cut first\n");
        return (2);
    }
    if (wasm_cut_pick(argv[1], text, sizeof(text))) {
        printf("%s\n", text);
        return (2);
    }
    argv[1] = argv[0];
    return (run(argc - 1, argv + 1));
    #else
    return (run(argc, argv));
    #endif
}

#endif
