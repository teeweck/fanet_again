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

    /**
     * @class FANETAppHelper
     * @brief Provides utility functions to install and configure FANET applications in an NS-3 simulation.
     *
     * This class automates the setup of GDTApp and ClusterNodeApp applications and supports installation of test traffic generators
     * such as point-to-point and broadcast messaging across FANET clusters.
     */
    class FANETAppHelper : public Object
    {
        public:
            /**
             * @brief Get the NS-3 TypeId for this class.
             * 
             * @return TypeId The type ID.
             */
            static TypeId GetTypeId(); 

            /// @brief FANETAppHelper Constructor
            FANETAppHelper();

            /// @brief FANETAppHelper Destructor
            virtual ~FANETAppHelper();

            /**
             * @brief Sets up internal references to topology and addressing helpers.
             * 
             * @param fanet Pointer to the FANET topology helper.
             * @param ipv4 Pointer to the FANET address helper.
             */
            void Setup(Ptr<FANETTopologyHelper> app, Ptr<FANETAddressHelper> ipv4);

            /**
             * @brief Installs basic FANET applications (GDTApp and ClusterNodeApp) to nodes.
             * 
             * @param simDuration The total simulation duration.
             */
            void InstallBasicFanetApp(double simDuration);

            /**
             * @brief Installs a test application to generate point-to-point traffic between two nodes.
             * 
             * @param service Type of service to be used for the test.
             * @param startTime Time (in seconds) to start the test.
             * @param srcClus Source cluster ID.
             * @param srcClusNodeId Source node index within the cluster.
             * @param destClus Destination cluster ID.
             * @param destClusNodeId Destination node index within the cluster.
             * @param pktsToSend Number of packets to send.
             * @param interval Time interval between packets (in seconds).
             */
            void InstallTestP2P(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, 
                                    uint32_t destClusNodeId, uint32_t pktsToSend = 0, double interval = 0.0);
            
            /**
             * @brief Installs a test application to generate broadcast traffic within a cluster.
             * 
             * @param service Type of service to be used for the test.
             * @param startTime Time (in seconds) to start the test.
             * @param srcClus Source cluster ID.
             * @param srcClusNodeId Source node index within the cluster.
             * @param pktsToSend Number of packets to send.
             * @param interval Time interval between packets (in seconds).
             */
            void InstallTestClusterBroadcast(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t pktsToSend = 0, double interval = 0.0);
            
            /**
             * @brief Installs a test application to generate network-wide broadcast traffic.
             * 
             * @param service Type of service to be used for the test.
             * @param startTime Time (in seconds) to start the test.
             * @param srcClus Source cluster ID.
             * @param srcClusNodeId Source node index within the cluster.
             * @param pktsToSend Number of packets to send.
             * @param interval Time interval between packets (in seconds).
             */
            void InstallTestNetworkBroadcast(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t pktsToSend = 0, double interval = 0.0);

        private:

            /**
             * @brief Pointer to FANET topology helper for managing network topology.
             */
            Ptr<FANETTopologyHelper> m_fanet;

            /**
             * @brief Pointer to FANET IPv4 address helper for managing IP addressing.
             */
            Ptr<FANETAddressHelper> m_ipv4;

            /**
             * @brief Run a Packet Loss Rate (PLR) test from the given node to a destination.
             * 
             * @param node Source node from which the test is initiated.
             * @param startTime Simulation time to start the test.
             * @param destNodeId ID of the destination node.
             * @param destAddr IP address of the destination node.
             * @param pktsToSend Number of packets to send during the test.
             * @param interval Time interval between packets (in seconds).
             */
            void RunPLRTest(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr, uint32_t pktsToSend, double interval);

            /**
             * @brief Query the Packet Loss Rate (PLR) data collated in the destination node.
             * 
             * @param node Source node initiating the query.
             * @param startTime Simulation time to start the query.
             * @param destNodeId ID of the destination node.
             * @param destAddr IP address of the destination node.
             */
            void RunPLRQuery(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);

            /**
             * @brief Update latency information between two nodes.
             * 
             * @param node Source node initiating the update.
             * @param startTime Simulation time to start the update.
             * @param destNodeId ID of the destination node.
             * @param destAddr IP address of the destination node.
             */
            void RunLatencyUpdate(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);

            /**
             * @brief Query the latency data collated in the destination node.
             * 
             * @param node Source node initiating the query.
             * @param startTime Simulation time to start the query.
             * @param destNodeId ID of the destination node.
             * @param destAddr IP address of the destination node.
             */
            void RunLatencyQuery(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);

            /**
             * @brief Retrieve RSSI (Received Signal Strength Indicator) data collated in the destination node.
             * 
             * @param node Source node initiating the retrieval.
             * @param startTime Simulation time to start the retrieval.
             * @param destNodeId ID of the destination node.
             * @param destAddr IP address of the destination node.
             */
            void RunRSSIRetrival(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);

            /**
             * @brief Retrieve congestion status data collated in the destination node.
             * 
             * @param node Source node initiating the retrieval.
             * @param startTime Simulation time to start the retrieval.
             * @param destNodeId ID of the destination node.
             * @param destAddr IP address of the destination node.
             */
            void RunCongestionStatusRetrival(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr);

            /**
             * @brief Run a specific FANET service test such as PLR, latency, RSSI, or congestion status.
             * 
             * @param service Type of service to run (e.g., PLR test, latency query).
             * @param node Source node initiating the test.
             * @param startTime Simulation time to start the test.
             * @param destNodeId ID of the destination node.
             * @param destAddr IP address of the destination node.
             * @param pktsToSend Number of packets to send (used for applicable services).
             * @param interval Time interval between packets (used for applicable services).
             */
            void RunTest(ServiceType service, Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr, 
                        uint32_t pktsToSend, double interval);

    };
}



#endif