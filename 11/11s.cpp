/*
================================================================================
PRACTICAL 11: TCP BERKELEY SOCKETS CALCULATOR (ARITHMETIC & TRIGONOMETRY)
================================================================================
AIM:
  Write a program using TCP Berkeley socket primitives for wired/wireless
  network for:
    a. Calculator (Arithmetic: +, -, *, /, %, ^)
    b. Calculator (Trigonometry: sin, cos, tan, sec, csc, cot in degrees)
  Demonstrate packet traces using Wireshark in peer-to-peer mode.

THEORY:
  This client-server application uses TCP Berkeley sockets (socket, bind,
  listen, accept, connect, send, recv, shutdown, closesocket) to evaluate
  mathematical expressions remotely.
  - Client sends a request string (e.g., "arith 10 + 20" or "trig sin 30").
  - Server parses the request, computes the result (converting degrees to
    radians: rad = deg * pi / 180), handles division by zero / undefined values,
    and returns the result over the TCP connection.

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Peer-to-Peer Mode: Server binds INADDR_ANY; client defaults to 127.0.0.1
    or accepts an optional server IP as the last argument.
  - Wireshark Display Filter: tcp.port == 5006

HOW TO RUN:
  1. Compile:
       g++ 11s.cpp -o 11s.exe -lws2_32
  2. Start Wireshark capture with filter: tcp.port == 5006
  3. Terminal 1 (Server):
       .\11s.exe server
  4. Terminal 2 (Client):
       Part A (Arithmetic - quote *, %, ^ in PowerShell):
         .\11s.exe arith 10 + 20
         .\11s.exe arith 10 "*" 5
         .\11s.exe arith 2 "^" 3
         .\11s.exe arith 10 / 0
       Part B (Trigonometry - angle in degrees):
         .\11s.exe trig sin 30
         .\11s.exe trig cos 60
         .\11s.exe trig tan 45
         .\11s.exe trig tan 90
       Two PCs example:
         .\11s.exe arith 10 + 20 192.168.1.10
         .\11s.exe trig sin 30 192.168.1.10
  5. In Wireshark: Right-click packet -> Follow -> TCP Stream to see requests
     and computed results.
================================================================================
*/

#include <iostream>
#include <string>
#include <sstream>
#include <cmath>
#include <winsock2.h>
using namespace std;

const int PORT = 5006;
const double PI = acos(-1.0);

string recvAll(SOCKET s) {
    char buf[1024];
    string out;
    int n;
    while ((n = recv(s, buf, sizeof(buf), 0)) > 0) out.append(buf, n);
    return out;
}

string calculate(const string& req) {
    stringstream ss(req);
    string mode, op;
    double a, b, res = 0;
    ss >> mode;

    if (mode == "arith") {
        if (!(ss >> a >> op >> b)) return "Invalid arithmetic expression";
        if ((op == "/" || op == "%") && b == 0) return "Error: Division by zero";
        if (op == "+") res = a + b;
        else if (op == "-") res = a - b;
        else if (op == "*") res = a * b;
        else if (op == "/") res = a / b;
        else if (op == "%") res = fmod(a, b);
        else if (op == "^") res = pow(a, b);
        else return "Invalid operator";
    } else if (mode == "trig") {
        if (!(ss >> op >> a)) return "Invalid trigonometric expression";
        double rad = a * PI / 180.0, s = sin(rad), c = cos(rad);
        if ((op == "tan" || op == "sec") && fabs(c) < 1e-10) return "Undefined";
        if ((op == "cot" || op == "csc") && fabs(s) < 1e-10) return "Undefined";
        if (op == "sin") res = s;
        else if (op == "cos") res = c;
        else if (op == "tan") res = s / c;
        else if (op == "sec") res = 1.0 / c;
        else if (op == "csc") res = 1.0 / s;
        else if (op == "cot") res = c / s;
        else return "Invalid function";
    } else {
        return "Invalid mode";
    }

    if (!isfinite(res)) return "Undefined";
    if (fabs(res) < 1e-12) res = 0;
    return "Result: " + to_string(res);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  11s.exe server\n  11s.exe arith <a> <op> <b> [ip]\n  11s.exe trig <fn> <deg> [ip]\n";
        return 1;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    string mode = argv[1];
    if (mode == "server") {
        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(PORT);
        addr.sin_addr.s_addr = INADDR_ANY;

        if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR ||
            listen(sock, 5) == SOCKET_ERROR) {
            cout << "Bind/Listen failed\n";
            return 1;
        }
        cout << "Calculator Server listening on port " << PORT << "...\n";

        while (true) {
            SOCKET client = accept(sock, NULL, NULL);
            if (client == INVALID_SOCKET) break;
            string req = recvAll(client);
            string ans = calculate(req);
            cout << "Request: " << req << " -> " << ans << "\n";
            send(client, ans.c_str(), (int)ans.size(), 0);
            shutdown(client, SD_SEND);
            closesocket(client);
        }
    } else if ((mode == "arith" && (argc == 5 || argc == 6)) ||
               (mode == "trig" && (argc == 4 || argc == 5))) {
        const char* ip = "127.0.0.1";
        if (mode == "arith" && argc == 6) ip = argv[5];
        if (mode == "trig" && argc == 5) ip = argv[4];

        string req = mode + " " + argv[2] + " " + argv[3];
        if (mode == "arith") req += string(" ") + argv[4];

        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(PORT);
        addr.sin_addr.s_addr = inet_addr(ip);

        if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            cout << "Connection failed to " << ip << "\n";
            return 1;
        }
        send(sock, req.c_str(), (int)req.size(), 0);
        shutdown(sock, SD_SEND);
        cout << recvAll(sock) << "\n";
    } else {
        cout << "Invalid command\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
