/*
================================================================================
PRACTICAL 1: LINE CODING SCHEMES
================================================================================
AIM:
  Write a program in C++ to implement:
    a. Unipolar NRZ, Polar NRZ
    b. NRZ Inverted (NRZ-I), Bipolar AMI
    c. Manchester Encoding and Differential Manchester Encoding

THEORY:
  Line coding converts digital binary data (0s and 1s) into digital voltage
  signals for transmission over a physical medium.

  1. Unipolar NRZ:
     - Uses only one non-zero voltage level (+V).
     - Bit '1' -> +V (+), Bit '0' -> 0V (0).

  2. Polar NRZ (NRZ-L):
     - Uses two opposite voltage levels (+V and -V).
     - Bit '1' -> +V (+), Bit '0' -> -V (-).

  3. NRZ Inverted (NRZ-I):
     - Transition (inversion of voltage level) at start of bit '1'.
     - No transition for bit '0'.

  4. Bipolar AMI (Alternate Mark Inversion):
     - Uses three voltage levels (+V, 0, -V).
     - Bit '0' -> 0V (0).
     - Bit '1' -> alternates between +V (+) and -V (-).

  5. Manchester Encoding (IEEE 802.3 convention):
     - Every bit has a mid-bit transition for clock synchronization.
     - Bit '0' -> High-to-Low (+ -)
     - Bit '1' -> Low-to-High (- +)

  6. Differential Manchester Encoding:
     - Always transitions in the middle of every bit.
     - Bit '0' -> transition at the start of the bit interval.
     - Bit '1' -> no transition at the start of the bit interval.

SETUP:
  - Compiler: MinGW g++ (or any C++11/14 compiler).
  - No external libraries or network setup needed.

HOW TO RUN:
  1. Open PowerShell in folder "1":
       cd C:\Users\rohan\Downloads\cn_exam_practical\1
  2. Compile:
       g++ 1s.cpp -o 1s.exe
  3. Run:
       .\1s.exe
  4. Sample Input:
       Enter binary data: 1011001
       Choose options 1 to 6 from the menu to see levels and ASCII waveforms.
================================================================================
*/

#include <iostream>
#include <vector>
#include <string>
using namespace std;

string names[] = {
    "", "Unipolar NRZ", "Polar NRZ", "NRZ Inverted",
    "Bipolar AMI", "Manchester", "Differential Manchester"
};

vector<int> encode(const string& bits, int choice) {
    vector<int> sig;
    int level = (choice == 6) ? 1 : -1;

    for (char b : bits) {
        int a = 0, c = 0;
        if (choice == 1) {                  // Unipolar NRZ
            a = c = (b == '1') ? 1 : 0;
        } else if (choice == 2) {           // Polar NRZ
            a = c = (b == '1') ? 1 : -1;
        } else if (choice == 3) {           // NRZ Inverted
            if (b == '1') level = -level;
            a = c = level;
        } else if (choice == 4) {           // Bipolar AMI
            if (b == '1') level = -level;
            a = c = (b == '1') ? level : 0;
        } else if (choice == 5) {           // Manchester
            a = (b == '0') ? 1 : -1;
            c = -a;
        } else if (choice == 6) {           // Differential Manchester
            if (b == '0') level = -level;
            a = level;
            c = level = -level;
        }
        sig.push_back(a);
        sig.push_back(c);
    }
    return sig;
}

void display(const string& bits, int choice) {
    vector<int> sig = encode(bits, choice);
    cout << "\n=== " << names[choice] << " ===\n";
    cout << "Data   : " << bits << "\nLevels : ";
    for (size_t i = 0; i < sig.size(); i++) {
        cout << (sig[i] == 1 ? '+' : sig[i] == -1 ? '-' : '0');
        if (i % 2 == 1) cout << ' ';
    }
    cout << "\n\n     ";
    for (char b : bits) cout << b << "       ";
    cout << "\n";

    int rows[] = {1, 0, -1};
    for (int r : rows) {
        cout << (r == 1 ? "+V | " : r == 0 ? " 0 | " : "-V | ");
        for (int v : sig) cout << (v == r ? "----" : "    ");
        cout << "\n";
    }
}

string readBits() {
    string s;
    while (true) {
        cout << "Enter binary data: ";
        if (!(cin >> s)) return "";
        if (s.find_first_not_of("01") == string::npos) return s;
        cout << "Invalid! Use only 0 and 1.\n";
    }
}

int main() {
    string bits = readBits();
    if (bits.empty()) return 0;

    int choice;
    while (true) {
        cout << "\n--- LINE CODING MENU (Data: " << bits << ") ---\n";
        for (int i = 1; i <= 6; i++) cout << i << ". " << names[i] << "\n";
        cout << "7. Enter new data\n0. Exit\nChoice: ";
        if (!(cin >> choice) || choice == 0) break;

        if (choice >= 1 && choice <= 6) display(bits, choice);
        else if (choice == 7) { bits = readBits(); if (bits.empty()) break; }
        else cout << "Invalid choice!\n";
    }
    return 0;
}
