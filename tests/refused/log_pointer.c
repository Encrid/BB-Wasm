/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"

void say(const char *text)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, text, 0, 0);
}
