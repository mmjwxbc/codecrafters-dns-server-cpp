#include "utils.h"
#include <cstdint>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
size_t parse_question(DNSQuestion *question, char* buffer) {
    question->name = buffer;
    question->qtype = ntohs(*(uint16_t*)(buffer + strlen(question->name) + 1));
    question->qclass = ntohs(*(uint16_t*)(buffer + strlen(question->name) + 3));
    return strlen(question->name) + 1 + 4;
}