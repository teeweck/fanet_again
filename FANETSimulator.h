#ifndef FANET_SIMULATOR_H
#define FANET_SIMULATOR_H

// Helper Classes Includes
#include "ns3/fanet-module.h"

namespace ns3 
{
    class FANETSimulator : public Object
    {
        private:

            // Variables to store basic information of the network

            /// @brief Number of clusters in the FANET.
            uint32_t nClusters;

            /// @brief Number of cluster nodes in each cluster.
            std::vector<uint32_t> nClusterNodes;

            std::string nClusterNodesString;

            /// @brief File name for NetAnim to run on.
            std::string fileName;

            /// @brief Duration of each cycle in TDMA
            uint32_t cycleDuration;

            double simDuration;

            std::unordered_map<std::string, WifiStandard> wifiStandardMap = {
                {"WIFI_STANDARD_80211a", WIFI_STANDARD_80211a},
                {"WIFI_STANDARD_80211b", WIFI_STANDARD_80211b},
                {"WIFI_STANDARD_80211g", WIFI_STANDARD_80211g},
                {"WIFI_STANDARD_80211p", WIFI_STANDARD_80211p},
                {"WIFI_STANDARD_80211n", WIFI_STANDARD_80211n},
                {"WIFI_STANDARD_80211ac", WIFI_STANDARD_80211ac},
                {"WIFI_STANDARD_80211ax", WIFI_STANDARD_80211ax},
                {"WIFI_STANDARD_80211ad", WIFI_STANDARD_80211ad},
                {"WIFI_STANDARD_80211be", WIFI_STANDARD_80211be}
            };

            std::unordered_map<std::string, RoutingProtocol> routingProtocolMap = {
                {"AODV", AODV},
                {"OLSR", OLSR},
                {"DSDV", DSDV},
                {"DSR", DSR}
            };

            // Methods
            
            /// @brief Obtain from user, the number of clusters to simulate
            void GetNClusters();
            
            /// @brief Obtain from user, the number of nodes in each cluster to simulator
            void GetNClusterNodes();

            /**
             * @brief Setting all the clusters to have nClusterMem nodes
             * 
             * @param nClusters Number of clusters
             * 
             * @param nClusterMem Number of nodes per cluster
             */
            void SetConstNClusterNodes(uint32_t nClusters, uint32_t nClusterNodes);

            /// @brief Obtain from user, the duration of each frame in TDMA
            void GetCycleDuration();

            void GetSimulationDuration();

            void CreateNetwork();
            void InstallDevices();
            void SetMobility();
            void SetRoutingProtocol();
            void AssignAddress();
            void SetUpNetAnim();
            void InstallApplications();

        public:
            static TypeId GetTypeId();
            /// @brief Create a FANET Simulator
            FANETSimulator();
            /// @brief Destroy the FANET Simulator
            ~FANETSimulator();

            /// @brief Helper for managing FANET topology.
            Ptr<FANETTopologyHelper> fanet;

            /// @brief Helper for configuring FANET devices.
            Ptr<FANETDeviceHelper> fanetDevices;

            /// @brief Helper for handling FANET node mobility.
            Ptr<FANETMobilityHelper> mobility;

            /// @brief Helper for setting up FANET routing protocols.
            Ptr<FANETRoutingHelper> router;

            /// @brief Helper for managing FANET IPv4 addressing.
            Ptr<FANETAddressHelper> ipv4;

            /// @brief Pointer to the FANET animation helper for visualization.
            FANETAnimationHelper *anim;

            Ptr<FANETAppHelper> appHelper;

            void ParseClusterNodesString();

            void Setup();

            /**
             * @brief Run basic simulation of the fanet
             * 
             * @param fileName Name of output file neccessary for NetAnim
             */
            void RunSimulation();

            void SetupSimulation(std::string jsonFilePath);

    };
}

#endif