#ifndef FANET_LATENCY_H
#define FANET_LATENCY_H

#include "ns3/FANETHeader.h"
#include "ns3/fanet-application.h"
#include "ns3/internet-module.h"


namespace ns3
{
    class LatencyManager : public Object
    {
        public:

            static TypeId GetTypeId();
            LatencyManager();
            virtual ~LatencyManager();

            void Setup(uint32_t nNodes);

            void StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval);
            
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
 
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, double sentTime);

            double GetLatency(uint32_t nodeId);

            double CalculateLatency(double sentTime, double rcvTime);
 
        private:
            std::vector<double> m_RTT;
    };
}

#endif