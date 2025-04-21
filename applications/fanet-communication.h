#ifndef FANET_COMMUNICATION_H
#define FANET_COMMUNICATION_H

#include "ns3/fanet-application.h"
#include "ns3/fanet-byte-tracker.h"

namespace ns3 
{
    class FANETCommunication
    {
        public:
            static FANETByteTracker byteTracker;
            static uint32_t timeoutCount;
            static int SendPacket(Ptr<FANETApplication> app, Ptr<Packet> packet, Ipv4Address destAddr);
            static void ReceivePacket(Ptr<FANETApplication> app, Ptr<Socket> socket);
            static bool HasReceivedNetworkBroadcast(Ptr<FANETApplication> app, FANETHeader* header);
            static void HandleNetworkBroadcast(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

    };
}

#endif