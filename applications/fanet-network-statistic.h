#ifndef FANET_NETWORK_STATISTIC_H
#define FANET_NETWORK_STATISTIC_H

#include "ns3/core-module.h"    
#include "ns3/fanet-congestion.h"
#include "ns3/fanet-latency.h"
#include "ns3/fanet-plr.h"
#include "ns3/fanet-rssi.h"
#include "ns3/fanet-packet-processor.h"
#include "ns3/fanet-application.h"
#include "ns3/fanet-network-statistic-info.h"
#include "ns3/fanet-netstat-collection-manager.h"

namespace ns3
{
    class NetworkStatisticManager : public Object
    {
        public:
            /// @brief Manages the Packet Loss Ratio (PLR) service provided by the application.
            /// @details Responsible for handling PLR-related tasks, such as packet loss ratio
            ///          from device to device/cluster/network 
            Ptr<PLRManager> m_plrManager;
            Ptr<CongestionManager> m_congestionManager;
            Ptr<RSSIManager> m_rssiManager;
            Ptr<LatencyManager> m_latencyManager;
            Ptr<NetworkStatisticInfo> m_networkStatisticInfo;
            Ptr<NetstatCollectionManager> m_netstatCollectionManager;


            static TypeId GetTypeId();
            NetworkStatisticManager();
            virtual ~NetworkStatisticManager();
            void Setup(Ptr<Node> node, Ptr<FANETTopologyHelper> fanet);
            void RegisterNetStatHandlers(Ptr<FANETApplication> app);
            void StartNetStat(double interval);
            void ScheduleUpdateNetStat(double startTime);
            void RunAndScheduleUpdateNetStat(double interval);
            void QueryNetStat();
            

        private:

            double m_interval;
            uint32_t m_nNodes;
            uint32_t m_plrDataPktToSend;
            double m_plrDataPktInterval;
            double m_timeout;
            uint32_t m_maxRetries;
            double m_txPower;
            uint32_t m_congestionThreshold;
            Ptr<WifiNetDevice> netDevice;
            Ptr<FANETApplication> m_app;

            void UpdateNetStat();
            
    };
}

#endif