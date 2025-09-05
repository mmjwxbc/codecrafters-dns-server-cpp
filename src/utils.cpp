#include "utils.h"
#include <cstdint>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>

void parse_compress_name(char *name, char *buffer, size_t offset, size_t *p) {
    if(buffer[offset] == '\0') {
        return;
    }
    if((buffer[offset] & 0xff) == 0b11000000) {
        uint8_t len = (uint8_t) buffer[offset];
        parse_compress_name(name, buffer, offset, p);
        offset += 2;   
    } else {
        uint8_t len = (uint8_t) buffer[offset];
        memcpy(name + *p, buffer + offset, len + 1);
        *p = (*p) + len + 1;
        offset = offset + len + 1;
        parse_compress_name(name, buffer, offset, p);
    }
}
size_t parse_question(DNSQuestion *questions, char* buffer, uint16_t qd_count, size_t offset) {
    // for(int i = 0; i < qd_count; i++) {
        // questions[i].name = NULL;
        // char name[256];
        // size_t p = 0;
        // while(buffer[offset] != '\0') {
        //     if((buffer[offset] & 0xc0) == 0xc000) {
        //         size_t buffer_offset = ntohs(0x0fff & buffer[offset]);
        //         parse_compress_name(name, buffer, offset, &p);
        //         offset += 2;           
        //     } else {
        //         uint8_t len = (uint8_t) buffer[offset];
        //         memcpy(name + p, buffer + offset, len + 1);
        //         p = p + len + 1;
        //         offset += len + 1;
        //     }
        // }
        // name[p] = '\0';
        // offset += 1;
        // questions[i].name = (char*) malloc(p + 1);
        // memcpy(questions[i].name, name, p + 1);
        
        // questions[i].qtype = ntohs(*(uint16_t*)(buffer + offset));
        // offset += 2;
        // questions[i].qclass = ntohs(*(uint16_t*)(buffer + offset));
        // offset += 2;
    // }

    questions->name = NULL;
    char *name = (char*)malloc(256);
    size_t p = 0;
    while(buffer[offset] != '\0') {
        if((buffer[offset] & 0xc000) == 0xc000) {
            size_t buffer_offset = ntohs(0x3fff & buffer[offset]);
            parse_compress_name(name, buffer, offset, &p);
            offset += 2;           
        } else {
            uint8_t len = (uint8_t) buffer[offset];
            memcpy(name + p, buffer + offset, len + 1);
            p = p + len + 1;
            offset += len + 1;
        }
    }
    name[p] = '\0';
    offset += 1;
    questions->name = (char*) malloc(p + 1);
    memcpy(questions->name, name, p + 1);
    
    questions->qtype = ntohs(*(uint16_t*)(buffer + offset));
    offset += 2;
    questions->qclass = ntohs(*(uint16_t*)(buffer + offset));
    offset += 2;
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