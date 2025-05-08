#ifndef FANET_RSSI_H
#define FANET_RSSI_H

#include "ns3/node.h"
#include "ns3/node-container.h"
#include "ns3/FANETHeader.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/event-id.h"
#include "ns3/fanet-network-statistic-info.h"
#include "ns3/fanet-byte-tracker.h"

namespace ns3
{
    class FANETApplication;
    class RSSIManager : public Object
    { 
        public:
            static TypeId GetTypeId();
            static RSSITracker m_rssiTracker;

            void SetupTrace(Ptr<FANETApplication> app);
            RSSIManager();
            virtual ~RSSIManager();
            void Setup(double txPower, uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            int SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            int SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);

            void QueryNodeRssiData(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);

        private:
            double m_txPower;
            Ptr<PropagationLossModel> m_propModel;
            std::vector<uint32_t> m_retryCount;
            std::vector<EventId> m_timeoutEvent;

            double m_timeout;
            uint32_t m_maxRetries;
            Ptr<FANETTopologyHelper> m_fanet;

            double CalculateRSSI(Ptr<Node> srcNode, Ptr<Node> targetNode);
            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId);
    };
}

#endif