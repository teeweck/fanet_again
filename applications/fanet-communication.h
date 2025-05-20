#ifndef FANET_COMMUNICATION_H
#define FANET_COMMUNICATION_H

#include "ns3/fanet-application.h"
#include "ns3/fanet-byte-tracker.h"
#include <zlib.h>
#include <string.h>
#include <stdexcept>

namespace ns3 
{
    /// @brief Class that provide the utility for sending and receiving packets
    class FANETCommunication
    {
        public:
            static FANETByteTracker byteTracker;
            static PLRTracker plrTracker;
            static int SendPacket(Ptr<FANETApplication> app, Ptr<Packet> packet, Ipv4Address destAddr);
            static void ReceivePacket(Ptr<FANETApplication> app, Ptr<Socket> socket);
            static bool HasReceivedNetworkBroadcast(Ptr<FANETApplication> app, FANETHeader* header);
            static void HandleNetworkBroadcast(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            static std::string CompressString(const std::string& str, int level = Z_BEST_COMPRESSION);
            static std::string DecompressString(const std::string& str);
    };
}

#endif