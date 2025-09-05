#include "protocol.h"
#include "utils.h"
#include <arpa/inet.h>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <vector>

uint16_t build_flags(const dns_flags_t &req) {
  uint16_t f = 0;
  // QR 在 bit15
  f |= (1u << 15);                      // response
  f |= ((req.bits.opcode & 0xF) << 11); // opcode
  if (req.bits.aa)
    f |= (1u << 10);
  if (req.bits.tc)
    f |= (1u << 9);
  if (req.bits.rd)
    f |= (1u << 8);
  if (req.bits.ra)
    f |= (1u << 7);
  // z 在 bit6..4，这里可以直接赋 0
  f |= (req.bits.rcode & 0xF); // rcode bit3..0
  return f;
}

int main(int argc, char **argv) {
  // Flush after every std::cout / std::cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  // Disable output buffering
  setbuf(stdout, NULL);

  // You can use print statements as follows for debugging, they'll be visible
  // when running tests.
  std::cout << "Logs from your program will appear here!" << std::endl;
  char *resolver, *ip, *port;
  int resolver_fd = -1;
  struct sockaddr_in resolver_addr;
  socklen_t resolverAddrLen;
  if (argc == 3 && strcmp(argv[1], "--resolver") == 0) {
    std::cout << "resolver" << std::endl;
    resolver = argv[2];
    char *ip_str = strtok(resolver, ":");
    char *port_str = strtok(NULL, ":");
    if (!ip_str || !port_str) {
      std::cerr << "invalid resolver format ip:port" << std::endl;
      exit(1);
    }
    uint16_t port = atoi(port_str);
    resolver_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (resolver_fd < 0) {
      std::cerr << "failed to create socket" << std::endl;
      exit(1);
    }
    resolver_addr.sin_family = AF_INET;
    resolver_addr.sin_port = htons(port); // 端口号
    if (inet_pton(AF_INET, ip_str, &resolver_addr.sin_addr) <= 0) {
      perror("inet_pton failed");
      exit(1);
    }
    resolverAddrLen = sizeof(resolver_addr);
  }

  // Uncomment this block to pass the first stage
  int udpSocket;
  struct sockaddr_in clientAddress;

  udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
  if (udpSocket == -1) {
    std::cerr << "Socket creation failed: " << strerror(errno) << "..."
              << std::endl;
    return 1;
  }

  // Since the tester restarts your program quite often, setting REUSE_PORT
  // ensures that we don't run into 'Address already in use' errors
  int reuse = 1;
  if (setsockopt(udpSocket, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse)) <
      0) {
    std::cerr << "SO_REUSEPORT failed: " << strerror(errno) << std::endl;
    return 1;
  }

  sockaddr_in serv_addr = {
      .sin_family = AF_INET,
      .sin_port = htons(2053),
      .sin_addr = {htonl(INADDR_ANY)},
  };

  if (bind(udpSocket, reinterpret_cast<struct sockaddr *>(&serv_addr),
           sizeof(serv_addr)) != 0) {
    std::cerr << "Bind failed: " << strerror(errno) << std::endl;
    return 1;
  }

  int bytesRead;
  char buffer[512];
  socklen_t clientAddrLen = sizeof(clientAddress);

  while (true) {
    // Receive data
    bytesRead = recvfrom(udpSocket, buffer, sizeof(buffer), 0,
                         reinterpret_cast<struct sockaddr *>(&clientAddress),
                         &clientAddrLen);
    if (bytesRead == -1) {
      perror("Error receiving data");
      break;
    }

    if ((size_t)bytesRead < sizeof(buffer))
      buffer[bytesRead] = '\0';
    // std::cout << "Received " << bytesRead << " bytes: " << buffer << std::endl;

    // Create an Request Header
    DNSHeader req_header;
    memcpy(&req_header, buffer, sizeof(req_header));

    // Create an Response Header
    DNSHeader res_header{
        .packet_id = req_header.packet_id,
        .dns_flags = req_header.dns_flags,
        .qd_count = req_header.qd_count,
        .an_count = req_header.qd_count,
        .ns_count = 0,
        .ar_count = 0,
    };
    // req_header.dns_flags.value = req_header.dns_flags.value;

    // uint16_t flags;
    // memcpy(&flags, buffer + 2, 2);
    // flags = ntohs(flags);
    // flags |= 1 << 15;
    // req_header.dns_flags.value = htons(flags);

    // res_header.dns_flags.bits.qr = 1;
    // res_header.dns_flags.bits.opcode = req_header.dns_flags.bits.opcode == 0
    // ? 0 : 4; dns_flags_t litter_dns_flags; litter_dns_flags.value =
    // ntohs(res_header.dns_flags.value); litter_dns_flags.bits.qr = 1;
    // litter_dns_flags.bits.rcode = litter_dns_flags.bits.opcode == 0 ? 0 : 4;
    // res_header.dns_flags.value = htons(litter_dns_flags.value);

    // for(int i = 0; i < sizeof(DNSHeader); i++) {
    //   for(int j = 0; j < 8; j++) {
    //     uint8_t f1 = *(((uint8_t *)(&res_header)) + i);
    //     uint8_t f2 = *(((uint8_t *)(&req_header)) + i);
    //     if(((f1 >> j) & 1) != ((f2 >> j) & 1)) {
    //       std::cout << " byte " << i << ", " << j << " bit = " << ((f1 >> j)
    //       & 1) << std::endl;

    //     }
    //   }
    // }

    // Create an Request Questions Array
    // DNSQuestion *req_question =
    //     (DNSQuestion *)malloc(sizeof(DNSQuestion) *
    //     ntohs(req_header.qd_count));
    // size_t read_bytes =
    //     parse_question(req_question, buffer, ntohs(req_header.qd_count));

    // send recv buffer
    char send_data[512];
    char recv_buf[512];
    size_t send_offset = 0, recv_offset = 0, ques_offset = sizeof(DNSHeader);
    // Send an Response Header
    memcpy(send_data + send_offset, &res_header, sizeof(DNSHeader));

    // send_data offset ? recv_buf offset
    send_offset += sizeof(DNSHeader);

    std::vector<DNSQuestion> questions;
    // offset: send_data
    for (int i = 0; i < ntohs(req_header.qd_count); i++) {

      DNSQuestion req_question;
      size_t prev_offset = ques_offset;
      std::cout << "ques_offset = " << ques_offset << std::endl;
      size_t next_offset =
          parse_question(&req_question, buffer, 1, ques_offset);
      ques_offset = next_offset;
      questions.push_back(req_question);
      // create an request header to resolver
      char send_resolver_data[512];
      size_t resolver_offset = 0;
      req_header.qd_count = htons(1);
      memcpy(send_resolver_data + resolver_offset, &req_header,
             sizeof(DNSHeader));
      resolver_offset += sizeof(DNSHeader);
      // std::cout << "resolver offset = " << resolver_offset << std::endl;
      // send to resolver

      // DNSQuestion res_question;
      // res_question.name = req_question.name;
      // res_question.qtype = htons(req_question.qtype);
      // res_question.qclass = htons(req_question.qclass);
      // send to resolver
      std::cout << "next offset = " << next_offset << " prev offset = " << std::endl;
      memcpy(send_resolver_data + resolver_offset, buffer + prev_offset,
             next_offset - prev_offset);
      resolver_offset += (next_offset - prev_offset);
      // std::cout << "resolver offset = " << resolver_offset << std::endl;
      // send to resolver
      // if (memcmp(buffer, send_resolver_data, bytesRead) != 0) {
      //   std::cout << "Fuck error question" << std::endl;
      // }
      // size_t name_len = get_name_len(res_question.name);
      // memcpy(send_data + send_offset, res_question.name, name_len);
      // memcpy(send_resolver_data + resolver_offset, res_question.name,
      // name_len); send_offset += name_len; resolver_offset += name_len;
      // memcpy(send_data + send_offset, &(res_question.qtype), 2);
      // memcpy(send_resolver_data + resolver_offset, &(res_question.qtype), 2);
      // send_offset += 2;
      // resolver_offset += 2;
      // memcpy(send_data + send_offset, &(res_question.qclass), 2);
      // memcpy(send_resolver_data + resolver_offset,
      //        &(res_question.qclass), 2);
      // send_offset += 2;
      // resolver_offset += 2;

      if (resolver_fd > 0) {
        char tmp_buf[512];
        if (sendto(resolver_fd, send_resolver_data, resolver_offset, 0,
                   reinterpret_cast<struct sockaddr *>(&resolver_addr),
                   sizeof(resolver_addr)) == -1) {
          perror("Failed to send resolver request");
        }
        // std::cout << "recv from resolver" << std::endl;

        size_t resolver_bytes_read =
            recvfrom(resolver_fd, tmp_buf, sizeof(tmp_buf), 0, NULL, NULL);
        // std::cout << "recv from resolver!!!" << std::endl;

        if (resolver_bytes_read == -1) {
          perror("Error receiving data");
          break;
        }
        DNSQuestion resolver_qustion;
        size_t next_offset = parse_question(&resolver_qustion, tmp_buf, 1, 12);
        memcpy(send_data + send_offset, tmp_buf + sizeof(DNSHeader),
               next_offset - sizeof(DNSHeader));
        memcpy(recv_buf + recv_offset, tmp_buf + next_offset,
               resolver_bytes_read - next_offset);
        // std::cout << "resolver_bytes_read =  " << resolver_bytes_read <<
        // std::endl; std::cout << "next_offset - sizeof(DNSHeader) = " <<
        // next_offset - sizeof(DNSHeader) << std::endl;
        send_offset += next_offset - sizeof(DNSHeader);
        // std::cout << "resolver_bytes_read - next_offset = " <<
        // resolver_bytes_read - next_offset << std::endl;
        recv_offset += (resolver_bytes_read - next_offset);
        // memcpy(send_data + send_offset, tmp_buf + 12, resolver_bytes_read -
        // sizeof(DNSHeader)); send_offset += (resolver_bytes_read -
        // sizeof(DNSHeader)); std::cout << resolver_bytes_read << std::endl;
        // memcpy(send_data + send_offset, tmp_buf, resolver_bytes_read);
        // send_offset += resolver_bytes_read;
        // memcpy(send_data + 2, tmp_buf + 2, 2);
        // for (int i = 0; i < sizeof(DNSHeader); i++) {
        //   for (int j = 0; j < 8; j++) {
        //     uint8_t f1 = *(((uint8_t *)(&res_header)) + i);
        //     uint8_t f2 = *(((uint8_t *)(tmp_buf)) + i);
        //     if (((f1 >> j) & 1) != ((f2 >> j) & 1)) {
        //       std::cout << " byte " << i << ", " << j
        //                 << " bit = " << ((f1 >> j) & 1) << std::endl;
        //     }
        //   }
        // }
      }
    }
    if (resolver_fd > 0) {
      memcpy(send_data + send_offset, recv_buf, recv_offset);
      send_offset += recv_offset;
    } else if (resolver_fd == 0) {
      for (int i = 0; i < ntohs(req_header.qd_count); i++) {
        DNSAnswer res_answer;
        res_answer.name = questions[i].name;
        res_answer.atype = htons(1);
        res_answer.aclass = htons(1);
        res_answer.ttl = htonl(60);
        res_answer.length = htons(4);
        res_answer.rdata = (char *)malloc(res_answer.length);
        strncpy(res_answer.rdata, "\x08\x08\x08\x08", 4);
        size_t name_len = get_name_len(res_answer.name);

        // Answer Name
        memcpy(send_data + send_offset, res_answer.name, name_len);
        send_offset += name_len;

        // Answer Type
        memcpy(send_data + send_offset, &(res_answer.atype), 2);
        send_offset += 2;

        // Answer Class
        memcpy(send_data + send_offset, &(res_answer.aclass), 2);
        send_offset += 2;

        // Answer TTL
        memcpy(send_data + send_offset, &(res_answer.ttl), 4);
        send_offset += 4;

        // Answer RDLENGTH
        memcpy(send_data + send_offset, &(res_answer.length), 2);
        send_offset += 2;

        // Answer RDATA
        memcpy(send_data + send_offset, res_answer.rdata, 4);
        send_offset += 4;
        free(res_answer.rdata);
      }
    }
    // Send response
    send_data[2] |= 0b10000000;
    // std::cout << "send offset = " << send_offset << std::endl;
    if (sendto(udpSocket, send_data, send_offset, 0,
               reinterpret_cast<struct sockaddr *>(&clientAddress),
               sizeof(clientAddress)) == -1) {
      perror("Failed to send response");
    }
  }
  close(udpSocket);
  return 0;
}
