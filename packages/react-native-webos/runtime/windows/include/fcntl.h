#pragma once

#include_next <fcntl.h>

#define O_CLOEXEC _O_NOINHERIT
