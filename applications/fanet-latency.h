#ifndef FANET_LATENCY_H
#define FANET_LATENCY_H

#include "ns3/FANETHeader.h"
#include "ns3/internet-module.h"
#include "ns3/FANETTopologyHelper.h"


namespace ns3
{
    typedef struct _RTTData 
    {
        double RTT;
        double lastUpdated;
    } RTTData;
    class FANETApplication;
    class LatencyManager : public Object
    {
        public:

            static TypeId GetTypeId();
            LatencyManager();
            virtual ~LatencyManager();

            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            void StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);
            
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
 
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, double sentTime);

            RTTData GetLatency(uint32_t nodeId);

            double CalculateLatency(double sentTime, double rcvTime);
 
        private:
            std::vector<RTTData> m_RTT;
            std::vector<uint32_t> m_retryCount;
            std::vector<EventId> m_timeoutEvent;

            double m_timeout;
            uint32_t m_maxRetries;
            Ptr<FANETTopologyHelper> m_fanet;

            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
    };
}

#endif