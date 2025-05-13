#ifndef FANET_PLR_H
#define FANET_PLR_H

#include "ns3/internet-module.h"
#include "ns3/FANETHeader.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/fanet-network-statistic-info.h"
#include "ns3/fanet-application.h"
#include "ns3/fanet-byte-tracker.h"

namespace ns3
{

    class FANETApplication;
    class PLRManager : public Object
    {
        public:
            static TypeId GetTypeId();
            static PLRTracker m_plrTracker;
            
            PLRManager();
            virtual ~PLRManager();

            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            void StartPLRTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval);
            void QueryNodePLRData(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);
            
            void HandleData(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            void SendData(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval);
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type);
            void ResendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, std::vector<RequestEvent>::iterator it);
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type);
            
            double CalculatePLR(uint32_t nodeId);

        private:
            std::vector<uint32_t> m_sequenceNumberPLR;
            std::vector<uint32_t> m_expectedSeqPLR;
            std::vector<uint32_t> m_receivedPacketsPLR;
            std::vector<uint32_t> m_lostPacketsPLR;
            std::vector<uint32_t> m_packetsSentPLR;
            std::vector<std::set<uint32_t>> m_seqNumRcv;

            std::vector<uint32_t> m_retryCount;
            std::map<uint32_t, std::vector<RequestEvent>> m_timeoutEvent;

            double m_timeout;
            uint32_t m_maxRetries;
            Ptr<FANETTopologyHelper> m_fanet;
            uint64_t curRequestId;

            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, uint64_t reqId);
            uint64_t GenerateRequestId();
            bool IsRequestInProgress(uint32_t nodeId, RequestType type);
    };
}


#endif