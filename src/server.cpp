#include "protocol.h"
#include "utils.h"
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

int main() {
  // Flush after every std::cout / std::cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  // Disable output buffering
  setbuf(stdout, NULL);

  // You can use print statements as follows for debugging, they'll be visible
  // when running tests.
  std::cout << "Logs from your program will appear here!" << std::endl;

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

    buffer[bytesRead] = '\0';
    std::cout << "Received " << bytesRead << " bytes: " << buffer << std::endl;

    DNSHeader req_header;
    memcpy(&req_header, buffer, sizeof(req_header));

    uint16_t net_flags;
    memcpy(&net_flags, buffer + 2, 2);
    req_header.dns_flags.value = ntohs(net_flags);

    // Create an empty response
    DNSHeader res_header{
        .packet_id = req_header.packet_id,
        .qd_count = req_header.qd_count,
        .an_count = req_header.qd_count,
        .ns_count = 0,
        .ar_count = 0,
    };
    
    dns_flags_t *ref = &(res_header.dns_flags);
    ref->bits.qr = 1;
    ref->bits.opcode = req_header.dns_flags.bits.opcode;
    ref->bits.aa = 0;
    ref->bits.aa = 0;
    ref->bits.rd = req_header.dns_flags.bits.rd;
    ref->bits.ra = 0;
    ref->bits.z = 0;
    ref->bits.rcode = req_header.dns_flags.bits.opcode == 0 ? 0 : 4;
    ref->value = ntohs(ref->value);


    DNSQuestion *req_question =
        (DNSQuestion *)malloc(sizeof(DNSQuestion) * ntohs(req_header.qd_count));
    size_t read_bytes =
        parse_question(req_question, buffer, ntohs(req_header.qd_count));
    for(int i = 0; i < ntohs(req_header.qd_count); i++) {
      std::cout << req_question[i].name << std::endl;
    }
    char send_data[512];
    memcpy(send_data, &res_header, sizeof(DNSHeader));
    size_t offset = sizeof(DNSHeader);
    for (int i = 0; i < ntohs(req_header.qd_count); i++) {
      // TODO
      DNSQuestion res_question;
      res_question.name = req_question[i].name;
      res_question.qtype = htons(req_question[i].qtype);
      res_question.qclass = htons(req_question[i].qclass);

      size_t name_len = get_name_len(res_question.name);
      memcpy(send_data + offset, res_question.name, name_len);
      offset += name_len;
      memcpy(send_data + offset, &(res_question.qtype),
             2);
      offset += 2;
      memcpy(send_data + offset,
             &(res_question.qclass), 2);
      offset += 2;
      
    }
    
    for(int i = 0; i < ntohs(req_header.qd_count); i++) {
      DNSAnswer res_answer;
      res_answer.name = req_question[i].name;
      res_answer.atype = htons(1);
      res_answer.aclass = htons(1);
      res_answer.ttl = htonl(60);
      res_answer.length = htons(4);
      res_answer.rdata = (char *)malloc(res_answer.length);
      strncpy(res_answer.rdata, "\x08\x08\x08\x08", 4);
      size_t name_len = get_name_len(res_answer.name);

      // memcpy(send_data + sizeof(DNSHeader) + name_len + 4, res_answer.name,
      // name_len); memcpy(send_data + sizeof(DNSHeader) + name_len + 4 +
      // name_len, &(res_answer.atype), 2); memcpy(send_data + sizeof(DNSHeader)
      // + name_len + 4 + name_len + 2, &(res_answer.aclass), 2);
      // memcpy(send_data + sizeof(DNSHeader) + name_len + 4 + name_len + 2 + 2,
      // &(res_answer.ttl), 4); memcpy(send_data + sizeof(DNSHeader) + name_len
      // + 4 + name_len + 2 + 2 + 4, &(res_answer.length), 2); memcpy(send_data
      // + sizeof(DNSHeader) + name_len + 4 + name_len + 2 + 2 + 4 + 2,
      // res_answer.rdata, res_answer.length);
    //   size_t offset = sizeof(DNSHeader) + name_len + 2 + 2; // Header + Question

      // Answer Name
      memcpy(send_data + offset, res_answer.name, name_len);
      offset += name_len;

      // Answer Type
      memcpy(send_data + offset, &(res_answer.atype), 2);
      offset += 2;

      // Answer Class
      memcpy(send_data + offset, &(res_answer.aclass), 2);
      offset += 2;

      // Answer TTL
      memcpy(send_data + offset, &(res_answer.ttl), 4);
      offset += 4;

      // Answer RDLENGTH
      memcpy(send_data + offset, &(res_answer.length), 2);
      offset += 2;

      // Answer RDATA
      memcpy(send_data + offset, res_answer.rdata, 4);
      offset += 4;
      free(res_answer.rdata);
    }

    // Send response
    if (sendto(udpSocket, send_data, offset, 0,
               reinterpret_cast<struct sockaddr *>(&clientAddress),
               sizeof(clientAddress)) == -1) {
      perror("Failed to send response");
    }
  }
  close(udpSocket);
  return 0;
}
