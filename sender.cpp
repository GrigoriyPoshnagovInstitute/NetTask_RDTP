#include "rdtp.h"
#include <ctime>

void send_packet_unreliable(SOCKET sock, sockaddr_in& addr, Packet& pkt) {
    if (rand() % 100 < PACKET_LOSS_RATE) {
        std::cout << "Packet " << pkt.seq_num << " lost (simulated)\n";
        return;
    }
    sendto(sock, (char*)&pkt, sizeof(pkt), 0, (sockaddr*)&addr, sizeof(addr));
    std::cout << "Packet " << pkt.seq_num << " sent\n";
}

int main() {
    srand(time(0));
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_IP, &serverAddr.sin_addr);

    DWORD timeout = 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    std::ifstream file("input.txt", std::ios::binary);
    if (!file.is_open()) {
        std::cout << "Error opening input.txt\n";
        return 1;
    }

    std::vector<char> file_buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    std::vector<Packet> packets;
    int total_bytes = file_buffer.size();
    int seq_counter = 0;

    for (int i = 0; i < total_bytes; i += DATA_SIZE) {
        Packet pkt;
        pkt.seq_num = seq_counter++;
        pkt.data_size = std::min(DATA_SIZE, total_bytes - i);
        memcpy(pkt.data, &file_buffer[i], pkt.data_size);
        pkt.checksum = calculate_checksum(pkt.data, pkt.data_size);
        packets.push_back(pkt);
    }

    Packet endPkt;
    endPkt.seq_num = seq_counter;
    endPkt.data_size = 0;
    endPkt.checksum = 0;
    packets.push_back(endPkt);

    int base = 0;
    int next_seq_num = 0;
    int total_packets = packets.size();

    while (base < total_packets) {
        while (next_seq_num < base + WINDOW_SIZE && next_seq_num < total_packets) {
            send_packet_unreliable(sock, serverAddr, packets[next_seq_num]);
            next_seq_num++;
        }

        AckPacket ack;
        sockaddr_in from;
        int fromLen = sizeof(from);
        int bytes_received = recvfrom(sock, (char*)&ack, sizeof(ack), 0, (sockaddr*)&from, &fromLen);

        if (bytes_received > 0) {
            std::cout << "Received ACK " << ack.ack_num << "\n";
            if (ack.ack_num >= base) {
                base = ack.ack_num + 1;
            }
        } else {
            std::cout << "Timeout, resending window from " << base << "\n";
            next_seq_num = base;
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}