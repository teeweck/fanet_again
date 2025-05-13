#ifndef FANET_LATENCY_H
#define FANET_LATENCY_H

#include "ns3/FANETHeader.h"
#include "ns3/internet-module.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/fanet-network-statistic-info.h"
#include "ns3/fanet-application.h"
#include "ns3/fanet-byte-tracker.h"

namespace ns3
{

    class FANETApplication;
    class LatencyManager : public Object
    {
        public:

            static TypeId GetTypeId();
            static RTTTracker m_rttTracker;
            
            LatencyManager();
            virtual ~LatencyManager();

            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            void MeasureLatencyToNode(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);
            void QueryNodeLatencyData(double startTime, uint32_t nodeId, Ipv4Address destAddress);
            
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
 
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type);
            void ResendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, std::vector<RequestEvent>::iterator it);
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type, double sentTime);

            double CalculateLatency(double sentTime, double rcvTime);
 
        private:
            std::map<uint32_t, std::vector<RequestEvent>> m_timeoutEvent;

            double m_timeout;
            uint32_t m_maxRetries;
            Ptr<FANETTopologyHelper> m_fanet;
            uint64_t curRequestId = 0;

            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, uint64_t reqId);
            uint64_t GenerateRequestId();
            bool IsRequestInProgress(uint32_t nodeId, RequestType type);
    };
}

#endif