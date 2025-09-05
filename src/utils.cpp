#include "utils.h"
#include <cstdint>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
size_t parse_question(DNSQuestion *question, char* buffer) {
    question->name = buffer;
    question->qtype = ntohs(*(uint16_t*)(buffer + strlen(question->name) + 1));
    std::cout << "parse question type = " << question->qtype << std::endl;
    question->qclass = ntohs(*(uint16_t*)(buffer + strlen(question->name) + 3));
    std::cout << "parse question class = " << question->qclass << std::endl;
    return strlen(question->name) + 1 + 4;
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