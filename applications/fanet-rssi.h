#ifndef FANET_RSSI_H
#define FANET_RSSI_H

#include "ns3/node.h"
#include "ns3/node-container.h"
#include "ns3/FANETHeader.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/event-id.h"
#include "ns3/fanet-network-statistic-info.h"

namespace ns3
{
    class FANETApplication;
    class RSSIManager : public Object
    { 
        public:
            static TypeId GetTypeId();

            void SetupTrace(Ptr<FANETApplication> app);
            RSSIManager();
            virtual ~RSSIManager();
            void Setup(double txPower, uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            double GetRSSI(uint32_t nodeId);
            std::vector<double> GetAllRSSI();
            void UpdateRSSI(Ptr<Node> targetNode, NodeContainer nodes, double interval = 0, bool isRecursive = false);
            void UpdateRSSIV2(uint32_t nodeId, double rssi, double time);

            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            int SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            int SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);

            void ScheduleRSSIUpdate(Ptr<FANETApplication> app, NodeContainer nodes, double startTime, double interval = 0, bool isRecursive = false);
            void StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);

        private:
            double m_txPower;
            std::vector<double> m_RSSI;
            std::vector<RSSIData> m_networkRSSI;
            Ptr<PropagationLossModel> m_propModel;
            std::vector<uint32_t> m_retryCount;
            std::vector<EventId> m_timeoutEvent;

            double m_timeout;
            uint32_t m_maxRetries;
            Ptr<FANETTopologyHelper> m_fanet;

            double CalculateRSSI(Ptr<Node> srcNode, Ptr<Node> targetNode);
            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            void StoreRSSI(uint32_t nodeId, std::vector<double> rssi, double time);
    };
}

#endif