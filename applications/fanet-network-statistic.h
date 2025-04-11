#ifndef FANET_NETWORK_STATISTIC_H
#define FANET_NETWORK_STATISTIC_H

#include "ns3/core-module.h"    
#include "ns3/fanet-congestion.h"
#include "ns3/fanet-latency.h"
#include "ns3/fanet-plr.h"
#include "ns3/fanet-rssi.h"
#include "ns3/fanet-packet-processor.h"

namespace ns3
{
    class NetworkStatisticManager : public Object
    {
        public:

            Ptr<CongestionManager> m_congestionManager;
            Ptr<RSSIManager> m_rssiManager;
            Ptr<LatencyManager> m_latencyManager;
            Ptr<PLRManager> m_plrManager;

            static TypeId GetTypeId();
            NetworkStatisticManager();
            virtual ~NetworkStatisticManager();
            void Setup(Ptr<Node> node);
            void RegisterNetStatHandlers(Ptr<FANETPacketProcessor> pktProcessor, Ptr<FANETApplication> app);
            void StartNetStat(double interval);

        private:

            double m_interval;
            uint32_t m_nNodes;
            double m_timeout;
            uint32_t m_maxRetries;
            double m_txPower;
            uint32_t m_congestionThreshold;
            Ptr<WifiNetDevice> netDevice;

            void ObtainNetStat();
    };
}

#endif