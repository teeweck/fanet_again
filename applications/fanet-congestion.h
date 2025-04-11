#ifndef FANET_CONGESTION_H
#define FANET_CONGESTION_H

#include "ns3/node.h"
#include "ns3/tdma-wifi-mac.h"
#include "ns3/FANETHeader.h"
#include "ns3/fanet-packet-processor.h"

namespace ns3
{
    class FANETApplication;
    class CongestionManager : public Object
    {
        public: 
            static TypeId GetTypeId();
            CongestionManager();
            virtual ~CongestionManager();
            void Setup(uint32_t nNodes, Ptr<TdmaWifiMac> mac, size_t congestionThreshold);

            void StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);

            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            bool isCongested(Ptr<FANETPacketProcessor> packetProcessor);
        
        private:
            Ptr<TdmaWifiMac> m_mac;
            bool m_isCongested;
            uint32_t m_congestionTreshold;
            std::vector<bool> m_congestionStatus;
    }; 
}

#endif