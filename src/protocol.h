#pragma once
#include <cstdint>

typedef union {
    uint16_t value;
    struct {
// #if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
//         // Big Endian
        // uint16_t qr:1;       // Query/Response
        // uint16_t opcode:4;   // Operation Code
        // uint16_t aa:1;       // Authoritative Answer
        // uint16_t tc:1;       // Truncation
        // uint16_t rd:1;       // Recursion Desired
        // uint16_t ra:1;       // Recursion Available
        // uint16_t z:3;        // z(reserverd)
        // uint16_t rcode:4;    // Return Code
// #else
        uint16_t rcode:4;    // Return Code
        uint16_t z:3;        // z(reserverd)
        uint16_t ra:1;       // Recursion Available
        uint16_t rd:1;       // Recursion Desired
        uint16_t tc:1;       // Truncation
        uint16_t aa:1;       // Authoritative Answer
        uint16_t opcode:4;   // Operation Code
        uint16_t qr:1;       // Query/Response
// #endif
    } bits;
} dns_flags_t;

typedef struct DNSHeader {
    uint16_t packet_id;
    dns_flags_t dns_flags;
    uint16_t qd_count;
    uint16_t an_count;
    uint16_t ns_count;
    uint16_t ar_count;
} DNSHeader;

typedef struct DNSQuestion {
    char *name;
    uint16_t qtype;
    uint16_t qclass;
} DNSQuestion;

typedef struct DNSAnswer {
    char *name;
    uint16_t atype;
    uint16_t aclass;
    uint32_t ttl;
    uint16_t length;
    char* rdata;
} DNSAnswer;