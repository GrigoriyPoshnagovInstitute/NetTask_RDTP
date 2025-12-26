#include "rdtp.h"

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in serverAddr, clientAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SERVER_PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(sock, (sockaddr*)&serverAddr, sizeof(serverAddr));

    std::ofstream file("output.txt", std::ios::binary);
    int expected_seq = 0;
    int clientLen = sizeof(clientAddr);
    Packet pkt;

    std::cout << "Receiver started on port " << SERVER_PORT << "\n";

    while (true) {
        int bytes = recvfrom(sock, (char*)&pkt, sizeof(pkt), 0, (sockaddr*)&clientAddr, &clientLen);
        if (bytes > 0) {
            if (pkt.data_size == 0 && pkt.seq_num == expected_seq) {
                AckPacket ack;
                ack.ack_num = pkt.seq_num;
                sendto(sock, (char*)&ack, sizeof(ack), 0, (sockaddr*)&clientAddr, clientLen);
                std::cout << "File transfer complete.\n";
                break;
            }

            unsigned long calc_sum = calculate_checksum(pkt.data, pkt.data_size);

            if (pkt.seq_num == expected_seq && pkt.checksum == calc_sum) {
                std::cout << "Packet " << pkt.seq_num << " received OK\n";
                file.write(pkt.data, pkt.data_size);

                AckPacket ack;
                ack.ack_num = expected_seq;
                sendto(sock, (char*)&ack, sizeof(ack), 0, (sockaddr*)&clientAddr, clientLen);
                expected_seq++;
            } else {
                std::cout << "Packet " << pkt.seq_num << " ignored (Expected " << expected_seq << ")\n";
                AckPacket ack;
                ack.ack_num = expected_seq - 1;
                sendto(sock, (char*)&ack, sizeof(ack), 0, (sockaddr*)&clientAddr, clientLen);
            }
        }
    }

    file.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}