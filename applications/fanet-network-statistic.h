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
            Ptr<PLRManager> m_plrManager;
            /// @brief Manages the Congestion Status service provided by the application.
            Ptr<CongestionManager> m_congestionManager;
            /// @brief Manages the RSSI service provided by the application.
            Ptr<RSSIManager> m_rssiManager;
            /// @brief Manages the latency test service provided by the application.
            Ptr<LatencyManager> m_latencyManager;
            /// @brief Stores all the netstat Informations
            Ptr<NetworkStatisticInfo> m_networkStatisticInfo;
            /// @brief Manages the Netstat collection service provided by the application.
            Ptr<NetstatCollectionManager> m_netstatCollectionManager;

            /// @brief Method to register the class attributes in NS3
            /// @return TypeId
            static TypeId GetTypeId();

            /// @brief Constructor of NetworkStatisticManager
            NetworkStatisticManager();

            /// @brief Destructor of NetworkStatisticManager
            virtual ~NetworkStatisticManager();

            /// @brief Method to setup all the netstat managers
            /// @param node Pointer to the node
            /// @param fanet FANETTopologyHelper for the managers to know the topology of the network
            void Setup(Ptr<Node> node, Ptr<FANETTopologyHelper> fanet);

            /// @brief Method to register all the handlers for all the netstatManagers
            /// @param app Pointer to the app
            void RegisterNetStatHandlers(Ptr<FANETApplication> app);

            /// @brief Start the periodic updating of Netstat metrics
            /// @param interval Interval of update
            void StartNetStat(double interval);

            /// @brief Schedule a 1 time netstat update
            /// @param startTime Relative time before the update starts
            void ScheduleUpdateNetStat(double startTime);

            /// @brief Runs the Netstat Update and schedule the next update
            /// @param interval Time before the next update starts
            void RunAndScheduleUpdateNetStat(double interval);

            /// @brief Method for Cluster heads to gather and collate all the netstats from the cluster
            void QueryNetStat();

        private:
            /// @brief Pointer to the application
            Ptr<FANETApplication> m_app;

            void UpdateNetStat();
            
    };
}

#endif