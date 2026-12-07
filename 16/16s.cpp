/*
================================================================================
PRACTICAL 16: DNS LOOKUP (DOMAIN/URL <-> IP ADDRESS)
================================================================================
AIM:
  Write a program for DNS lookup. Given an IP address as input, it should
  return the Domain Name / URL, and vice versa (Domain Name / URL -> IP).

THEORY:
  DNS (Domain Name System) translates human-readable domain names (e.g.,
  www.google.com) into IPv4 addresses (Forward Lookup) and IPv4 addresses into
  hostnames via PTR records (Reverse Lookup).
  - Forward Lookup: Uses gethostbyname() (or getaddrinfo()) to query DNS A
    records and retrieve the host's IPv4 address(es).
  - Reverse Lookup: Uses inet_addr() + gethostbyaddr() (or getnameinfo()) to
    query in-addr.arpa PTR records and retrieve the hostname.

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Active internet connection (or local DNS) required for public domains/IPs.

HOW TO RUN:
  1. Compile:
       g++ 16s.cpp -o 16s.exe -lws2_32
  2. Run:
       .\16s.exe
  3. Test Cases:
       Choice 1 (URL/Domain -> IP):
         Enter: dns.google           -> Expected: 8.8.8.8, 8.8.4.4
         Enter: https://example.com  -> Automatically strips https:// -> IP
       Choice 2 (IP -> URL/Domain):
         Enter: 8.8.8.8              -> Expected: dns.google
         Enter: 1.1.1.1              -> Expected: one.one.one.one
  4. Verify with Windows command:
       nslookup dns.google
       nslookup 8.8.8.8
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

// Strip optional http:// or https:// and path from URL
string extractHost(string input) {
    size_t pos = input.find("://");
    if (pos != string::npos) input = input.substr(pos + 3);
    pos = input.find('/');
    if (pos != string::npos) input = input.substr(0, pos);
    return input;
}

void forwardLookup(const string& url) {
    string host = extractHost(url);
    hostent* he = gethostbyname(host.c_str());
    if (!he) {
        cout << "Domain/URL not found!\n";
        return;
    }
    cout << "Host Name : " << he->h_name << "\nIP Address:\n";
    for (int i = 0; he->h_addr_list[i] != NULL; i++) {
        in_addr addr;
        addr.s_addr = *(u_long*)he->h_addr_list[i];
        cout << "  " << inet_ntoa(addr) << "\n";
    }
}

void reverseLookup(const string& ip) {
    unsigned long raw = inet_addr(ip.c_str());
    if (raw == INADDR_NONE) {
        cout << "Invalid IPv4 address!\n";
        return;
    }
    in_addr addr;
    addr.s_addr = raw;
    hostent* he = gethostbyaddr((const char*)&addr, sizeof(addr), AF_INET);
    if (!he) {
        cout << "Hostname not found for " << ip << "\n";
        return;
    }
    cout << "IP Address  : " << ip << "\n";
    cout << "Domain/URL  : " << he->h_name << "\n";
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    int choice;
    string input;
    while (true) {
        cout << "\n===== DNS LOOKUP =====\n";
        cout << "1. URL / Domain to IP Address\n";
        cout << "2. IP Address to URL / Domain\n";
        cout << "3. Exit\nChoice: ";
        if (!(cin >> choice) || choice == 3) break;

        if (choice == 1) {
            cout << "Enter URL or Domain: ";
            cin >> input;
            forwardLookup(input);
        } else if (choice == 2) {
            cout << "Enter IPv4 Address: ";
            cin >> input;
            reverseLookup(input);
        } else {
            cout << "Invalid choice!\n";
        }
    }

    WSACleanup();
    return 0;
}
