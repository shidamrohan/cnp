# Computer Networks (CN) Practicals (1–19)

Complete collection of Computer Networks practical programs (C++ / Winsock), Cisco Packet Tracer topologies (`.pkt`), Wireshark packet captures (`.pcap`), and step-by-step **Theory, Setup, and How-to-Run** guides.

> **Recommended files:** Every coding practical includes a simplified, MinGW-tested `*s.cpp` program with Theory, Setup, and Run instructions at the top of the file.

## List of Experiments

| # | Practical | Files |
|---|---|---|
| 1 | Line Coding (Unipolar NRZ, Polar NRZ, NRZ-I, Bipolar AMI, Manchester, Diff. Manchester) | [1/1s.cpp](1/1s.cpp), [1/1.cpp](1/1.cpp) |
| 2 | Small Network Setup, Networking Commands & Packet Tracer Switch/Router Config | [2/Practical_2_Networking_Commands_and_PacketTracer.txt](2/Practical_2_Networking_Commands_and_PacketTracer.txt), [2/Practical_2_Blank_9.0.0.pkt](2/Practical_2_Blank_9.0.0.pkt) |
| 3 | Hamming Code (7/8-bit ASCII) Error Detection & Correction + Wireshark | [3/3s.cpp](3/3s.cpp), [3/3.cpp](3/3.cpp), [3/3tcp.cpp](3/3tcp.cpp) |
| 4 | CRC Error Detection & Recovery + Wireshark | [4/4s.cpp](4/4s.cpp), [4/4.cpp](4/4.cpp), [4/4tcp.cpp](4/4tcp.cpp) |
| 5 | One-Bit ARQ (Stop-and-Wait) Sliding Window Protocol + Wireshark | [5/5s.cpp](5/5s.cpp), [5/5.cpp](5/5.cpp), [5/5tcp.cpp](5/5tcp.cpp) |
| 6 | Go-Back-N Sliding Window Protocol + Wireshark | [6/6s.cpp](6/6s.cpp), [6/6.cpp](6/6.cpp), [6/6tcp.cpp](6/6tcp.cpp) |
| 7 | Selective Repeat Sliding Window Protocol + Wireshark | [7/7s.cpp](7/7s.cpp), [7/7.cpp](7/7.cpp), [7/7tcp.cpp](7/7tcp.cpp) |
| 8 | Dynamic Routing Deployment via Single-Area OSPFv2 | [8/Practical_8_Single_Area_OSPFv2.txt](8/Practical_8_Single_Area_OSPFv2.txt), [8/OSPF_Topology_9.0.0.pkt](8/OSPF_Topology_9.0.0.pkt) |
| 9 | Dynamic Routing Deployment via RIP | [9/Practical_9_RIP.txt](9/Practical_9_RIP.txt), [9/RIP_Topology_9.0.0.pkt](9/RIP_Topology_9.0.0.pkt) |
| 10 | TCP Berkeley Sockets: Say Hello & File Transfer + Wireshark | [10/10s.cpp](10/10s.cpp), [10/10.cpp](10/10.cpp) |
| 11 | TCP Berkeley Sockets: Arithmetic & Trigonometry Calculator + Wireshark | [11/11s.cpp](11/11s.cpp), [11/11.cpp](11/11.cpp) |
| 12 | TCP Berkeley Sockets: Audio & Video File Transfer + Wireshark | [12/12s.cpp](12/12s.cpp), [12/12.cpp](12/12.cpp) |
| 13 | UDP Berkeley Sockets: File Transfer (Script, Text, Audio, Video) + Wireshark | [13/13s.cpp](13/13s.cpp), [13/13.cpp](13/13.cpp) |
| 14 | Packet Format Analysis (Ethernet, IP, TCP, UDP) in Wireshark / Fiddler | [14/Practical_14_Packet_Format_Analysis.txt](14/Practical_14_Packet_Format_Analysis.txt) |
| 15 | Subnetting & IP Addressing Schemes in Packet Tracer | [15/Practical_15_Subnetting.txt](15/Practical_15_Subnetting.txt), [15/Subnetting_Topology_9.0.0.pkt](15/Subnetting_Topology_9.0.0.pkt) |
| 16 | DNS Lookup (URL/Domain ↔ IP Address) | [16/16s.cpp](16/16s.cpp), [16/16.cpp](16/16.cpp) |
| 17 | Program to Analyze Ethernet, IP, TCP & UDP Packets from Wireshark `.pcap` | [17/17s.cpp](17/17s.cpp), [17/17.cpp](17/17.cpp), [17/capture.pcap](17/capture.pcap) |
| 18 | TCP Multithreaded Full-Duplex Chat + Wireshark | [18/18s.cpp](18/18s.cpp), [18/18.cpp](18/18.cpp) |
| 19 | UDP Multithreaded Full-Duplex Chat + Wireshark | [19/19s.cpp](19/19s.cpp), [19/19.cpp](19/19.cpp) |

## Quick Compile (Windows / MinGW g++)

- **Non-socket programs (1, 17):**
  ```powershell
  g++ 1\1s.cpp -o 1\1s.exe
  ```
- **Winsock programs (3–7, 10–13, 16, 18, 19):**
  ```powershell
  g++ 10\10s.cpp -o 10\10s.exe -lws2_32
  ```
