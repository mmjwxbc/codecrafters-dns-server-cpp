#pragma once
#include "protocol.h"
#include <stddef.h>
size_t parse_question(DNSQuestion *question, char* buffer, uint16_t qd_count, size_t offset);
size_t get_name_len(const char* name); 