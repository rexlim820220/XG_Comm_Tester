#include <iostream>
#include <string>
#include <vector>
#include "XgClient.h"
#include "XgProtocol.h"

static void printUsage(const char* prog) {
    std::cout << "XG_Comm_Tester - Keyence XG-X Custom Command Tool\n\n"
              << "Usage:\n"
              << "  " << prog << " <ip> <port> <commandId> [p1] [p2] [p3]\n\n"
              << "Examples:\n"
              << "  " << prog << " 192.168.0.10 8500 15\n"
              << "  " << prog << " 192.168.0.10 8500 2 100.5 200.1 0.0\n\n"
              << "Parameters:\n"
              << "  ip         Controller IP address\n"
              << "  port       TCP port (default: 8500)\n"
              << "  commandId  XG-X custom command number\n"
              << "  p1-p3      Numeric parameters (only if command requires them)\n";
}

static void printResponse(const xg::Response& r, const char* label) {
    std::cout << label << ": ";
    switch (r.type) {
        case xg::Response::ACK:
            std::cout << "OK (CC)\n";
            break;
        case xg::Response::ERROR:
            std::cout << "ERROR code=" << r.errorCode << "\n";
            break;
        case xg::Response::DATA: {
            for (size_t i = 0; i < r.values.size(); ++i) {
                if (i) std::cout << ", ";
                std::cout << r.values[i];
            }
            std::cout << "\n";
            break;
        }
        case xg::Response::EMPTY:
        default:
            std::cout << "(no data / timeout)\n";
            break;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        printUsage(argv[0]);
        return 1;
    }

    std::string ip = argv[1];
    int port = std::atoi(argv[2]);
    int commandId = std::atoi(argv[3]);
    double p1 = (argc > 4) ? std::atof(argv[4]) : 0.0;
    double p2 = (argc > 5) ? std::atof(argv[5]) : 0.0;
    double p3 = (argc > 6) ? std::atof(argv[6]) : 0.0;
    bool hasParams = (argc >= 5);

    try {
        std::cout << "Connecting to " << ip << ":" << port << "...\n";
        xg::XgClient client(ip, port);
        std::cout << "Connected.\n\n";

        // Build and send command
        std::string cmd = xg::buildCommand(commandId, p1, p2, p3, hasParams);
        std::cout << "Sending: " << cmd.replace(cmd.size() - 1, 1, "") << "\n";
        client.send(cmd.c_str(), static_cast<int>(cmd.size()));

        // Receive Ack
        char buf[1024] = {};
        int n = client.recv(buf, sizeof(buf));
        buf[n > 0 ? n : 0] = '\0';
        xg::Response ack = xg::parseResponse(buf);
        printResponse(ack, "Ack");

        // Receive Data (if command returns data)
        n = client.recv(buf, sizeof(buf));
        buf[n > 0 ? n : 0] = '\0';
        xg::Response data = xg::parseResponse(buf);
        printResponse(data, "Data");

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
