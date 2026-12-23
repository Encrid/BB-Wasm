/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_SCAN_READS_H
    #define TEST_SCAN_READS_H

    #include <stdint.h>

constexpr int SCAN_READS = 17;

int scan_reads_seed(uint32_t *reach, uint64_t seed);
int scan_reads_reached(const uint32_t *reach);

#endif
