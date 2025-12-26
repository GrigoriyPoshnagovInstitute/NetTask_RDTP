#ifndef RDTP_H
#define RDTP_H

#include <iostream>
#include <vector>
#include <fstream>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 8888
#define DATA_SIZE 1024
#define WINDOW_SIZE 5
#define PACKET_LOSS_RATE 20

struct Packet {
    int seq_num;
    int data_size;
    unsigned long checksum;
    char data[DATA_SIZE];
};

struct AckPacket {
    int ack_num;
};

unsigned long calculate_checksum(const char* data, int size) {
    unsigned long sum = 0;
    for (int i = 0; i < size; i++) {
        sum += (unsigned char)data[i];
    }
    return sum;
}

#endif