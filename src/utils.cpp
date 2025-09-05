#include "utils.h"
#include <cstdint>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
size_t parse_question(DNSQuestion *question, char* buffer, uint16_t qd_count) {
    size_t offset = 12;
    for(int i = 0; i < qd_count; i++) {
        if((buffer[offset] & 0b11000000) == 0b11000000) {
            size_t buffer_offset = 0b00111111 & buffer[offset];
            question->name = buffer + offset;            
        } else {
            question->name = buffer + offset;
        }
        offset += get_name_len(question->name);
        question->qtype = ntohs(*(uint16_t*)(buffer + offset));
        offset += 2;
        question->qclass = ntohs(*(uint16_t*)(buffer + offset));
        offset += 2;
    }
    return offset;
}

size_t get_name_len(const char* name){
    size_t len = 0;
    while (true) {
        uint8_t label_len = (uint8_t)name[len];
        len += 1;
        if (label_len == 0) break;  // 遇到结束符
        len += label_len;            // 跳过 label 内容
    }
    return len; // 包含终止的 0
}