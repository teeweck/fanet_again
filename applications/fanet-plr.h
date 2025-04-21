#ifndef FANET_PLR_H
#define FANET_PLR_H

#include "ns3/internet-module.h"
#include "ns3/FANETHeader.h"
#include "ns3/FANETTopologyHelper.h"

namespace ns3
{
    typedef struct _PLRData {
        double plr;
        double lastUpdated;
    } PLRData;

    class FANETApplication;
    class PLRManager : public Object
    {
        public:
            static TypeId GetTypeId();
            PLRManager();
            virtual ~PLRManager();

            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            void StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval);

            
            void HandleData(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            void SendData(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval);
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            
            double GetPLR(uint32_t nodeId);

        private:
            std::vector<uint32_t> m_sequenceNumberPLR;
            std::vector<uint32_t> m_expectedSeqPLR;
            std::vector<uint32_t> m_receivedPacketsPLR;
            std::vector<uint32_t> m_lostPacketsPLR;
            std::vector<uint32_t> m_packetsSentPLR;
            std::vector<std::set<uint32_t>> m_seqNumRcv;

            std::vector<uint32_t> m_retryCount;
            std::vector<EventId> m_timeoutEvent;
            std::vector<PLRData> m_networkPLR;

            double m_timeout;
            uint32_t m_maxRetries;
            Ptr<FANETTopologyHelper> m_fanet;

            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            void StorePLR(uint32_t nodeId, double PLR, double time);
    };
}


#endif