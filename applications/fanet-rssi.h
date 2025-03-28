#ifndef FANET_RSSI_H
#define FANET_RSSI_H

#include "ns3/node.h"
#include "ns3/node-container.h"
#include "ns3/FANETHeader.h"
#include "ns3/fanet-application.h"
#include "ns3/propagation-loss-model.h"


namespace ns3
{
    class RSSIManager : public Object
    {
        public:
            static TypeId GetTypeId();
            RSSIManager();
            virtual ~RSSIManager();
            void Setup(double txPower, uint32_t nNodes);

            double GetRSSI(uint32_t nodeId);
            std::vector<double> GetAllRSSI();
            void UpdateRSSI(Ptr<Node> targetNode, NodeContainer nodes, double interval = 0, bool isRecursive = false);

            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            int SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
            int SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);

            void ScheduleRSSIUpdate(Ptr<FANETApplication> app, NodeContainer nodes, double startTime, double interval = 0, bool isRecursive = false);
            void StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);

        private:
            double m_txPower;
            std::vector<double> m_RSSI;
            Ptr<PropagationLossModel> m_propModel;

            double CalculateRSSI(Ptr<Node> srcNode, Ptr<Node> targetNode);
    };
}

#endif