#ifndef FANET_APP_HELPER_H
#define FANET_APP_HELPER_H

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/node.h"
#include "ns3/application.h"

#include "ns3/FANETTopologyHelper.h"
#include "ns3/FANETAddressHelper.h"
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"

#define GDT_CLUSTER 9999

namespace ns3
{
    /**
     * @brief Installs an application on an NS-3 node.
     * 
     * This template function creates an instance of the specified application type,
     * adds it to the given node, and sets its start and stop times. Additional setup
     * functions can be provided to configure the application.
     * 
     * @tparam T The type of the application to be installed (must inherit from ns3::Application).
     * @tparam Args Variadic template parameters for setup functions.
     * @param node The NS-3 node on which to install the application.
     * @param startTime The simulation time (in seconds) at which the application should start.
     * @param endTime The simulation time (in seconds) at which the application should stop.
     * @param setupFunctions One or more setup functions that take a Ptr<T> and configure the application.
     */
    template <typename T, typename... Args>
    void InstallApplication(Ptr<Node> node, double startTime, double endTime, Args&&... setupFunctions)
    {
        Ptr<T> app = CreateObject<T>();
        node->AddApplication(app);

        // Expand and call each setup function
        (setupFunctions(app), ...);

        app->SetStartTime(Seconds(startTime));
        app->SetStopTime(Seconds(endTime));
    }

    class FANETAppHelper : public Object
    {
        public:
            static TypeId GetTypeId(); 
            FANETAppHelper();
            virtual ~FANETAppHelper();
            void Setup(Ptr<FANETTopologyHelper> app, Ptr<FANETAddressHelper> ipv4);
            void InstallBasicFanetApp(double simDuration);

            void InstallTestP2P(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, 
                                    uint32_t destClusNodeId, uint32_t pktsToSend = 0, double interval = 0.0);
            void InstallTestClusterBroadcast(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t pktsToSend = 0, double interval = 0.0);
            void InstallTestNetworkBroadcast(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t pktsToSend = 0, double interval = 0.0);

            // void InstallPLRTestP2P(double startTime, uint32_t pktsToSend, double interval, 
            //                         uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, uint32_t destClusNodeId);
            // void InstallPLRTestClusterBroadcast(double startTime, uint32_t pktsToSend, double interval, uint32_t srcClus, uint32_t srcClusNodeId);
            // void InstallPLRTestNetworkBroadcast(double startTime, uint32_t pktsToSend, double interval, uint32_t srcClus, uint32_t srcClusNodeId);

            // void InstallLatencyTestP2P(double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, uint32_t destClusNodeId);
            // void InstallLatencyTestClusterBroadcast(double startTime, uint32_t srcClus, uint32_t srcClusNodeId);
            // void InstallLatencyTestNetworkBroadcast(double startTime, uint32_t srcClus, uint32_t srcClusNodeId);

            void InstallRSSIUpdate(double startTime, double interval);
            // void InstallRSSITestP2P(double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, uint32_t destClusNodeId);
            // void InstallRSSITestClusterBroadcast(double startTime, uint32_t srcClus, uint32_t srcClusNodeId);
            // void InstallRSSITestNetworkBroadcast(double startTime, uint32_t srcClus, uint32_t srcClusNodeId);

        private:
            uint16_t m_gdtPort;
            uint16_t m_clusterPort;
            uint32_t m_pktProcDelay;
            uint32_t m_pktSendDelay;
            double m_interval;
            uint32_t m_nNodes;
            double m_timeout;
            uint32_t m_maxRetries;
            double m_txPower;
            uint32_t m_congestionThreshold;
            uint32_t m_plrDataPktToSend;
            double m_plrDataPktInterval;
            Ptr<FANETTopologyHelper> m_fanet;
            Ptr<FANETAddressHelper> m_ipv4;
            void RunPLRTest(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr, uint32_t pktsToSend, double interval);
            void RunPLRQuery(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);
            void RunLatencyUpdate(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);
            void RunLatencyQuery(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);
            void RunRSSIRetrival(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);
            void RunCongestionStatusRetrival(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);

            void RunTest(ServiceType service, Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr, 
                            uint32_t pktsToSend, double interval);
    };
}



#endif