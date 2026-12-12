#ifndef NETWORK_H
#define NETWORK_H

// Copy this file to network.h and fill in your own addresses.
// network.h is not in git (see .gitignore), so your real addresses stay private.

// MAC address: from the sticker under the Arduino Ethernet board.
byte myMac[] = { 0x90, 0xA2, 0xDA, 0x00, 0x00, 0x00 };

IPAddress myIp(192, 168, 100, 50);         // this logger (a free, fixed address)
IPAddress myGateway(192, 168, 100, 1);     // the router
IPAddress myDns(192, 168, 100, 1);         // not used, Ethernet.begin() wants one
IPAddress mySubnet(255, 255, 255, 0);

// only these two get an answer from the web server
IPAddress allowNas(192, 168, 100, 10);     // the NAS
IPAddress allowTest(192, 168, 100, 20);    // the Mac while testing (later: the NAS again)

#endif
