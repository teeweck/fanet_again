#ifndef CLUSTER_NODE_PROMOTION_APP_H
#define CLUSTER_NODE_PROMOTION_APP_H

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/applications-module.h"
#include "ns3/FANETHeader.h"
#include "ns3/fanet-application.h"
#include "ns3/fanet-ch-promo.h"

namespace ns3
{

    typedef struct _ContactableNodesInfo {
        uint32_t nodeId;
        Ipv4Address addr;
    } ContactableNodesInfo;

    class ClusterNodeApp : public FANETApplication
    {
        /**
         * @class ClusterNodeApp
         * @brief FANET Application that handles cluster node operations
         */
        public:

            /// @brief Constructor for ClusterNodeApp
            ClusterNodeApp();

            /// @brief Destructor for ClusterNodeApp
            virtual ~ClusterNodeApp();

            //CHPromoManager chPromoManager;

            /**
             * @brief Configures the application with GDT IP, port and cluster Index
             * @param gdtIp The IP address of the GDT
             * @param port The port number used for communication
             * @param clusterIndex The index of the cluster
             */
            void SetUp(Ipv4Address gdtIp, NodeContainer clusterNodes, Ipv4InterfaceContainer clusterInterfaces, uint16_t port, uint32_t clusterIndex, Ipv4Address clusterBaseIP);

            /// @brief Enable NS_LOG_INFO for this component
            void EnableInfoLog() override;

            /// @brief Enable NS_LOG_DEBUG for this component
            void EnableDebugLog() override;

            /// @brief Getter method to get the cluster index of the node the application is installed in
            uint32_t GetClusterIndex();

            /// @brief Getter method to get the cluster interface base ip of the node the application is installed in   
            Ipv4Address GetClusterBaseIP();

            /// @brief Getter method to get the cluster interface broadcast ip of the node the application is installed in  
            Ipv4Address GetClusterBroadcastIP();

            /// @brief Getter method to get the common GDT interface IP
            Ipv4Address GetGdtIp();

            void PrintAddressBook();

        private:

            /// @brief Flag indication if the node is a cluster head
            bool m_isClusterHead;

            /// @brief Event ID for scheduled message sending
            EventId m_sendEvent; 

            /// @brief Cluster index the node belongs to
            uint32_t m_clusterIndex;

            /// @brief Base IP of the cluster the node with this application belongs to
            Ipv4Address m_clusterBaseIP;

            /// @brief Common GDT IP that all nodes in the network can send to
            Ipv4Address m_gdtIp;

            std::vector<ContactableNodesInfo> m_addressBook;

            /// @brief Starts the application
            virtual void StartApplication() override;

            /**
             * Stop the application
             */
            virtual void StopApplication() override;

            /**
             * @brief Initialise the application
             * 
             * Creates the socket and bind it to m_port and set up the call back function
             * to handle incoming packets
             */
            virtual void DoInitialize() override;


            /**
             * @brief Registers packet handlers for different FANET services.
             * 
             * This method overrides the base class implementation to register service-specific handlers,
             * ensuring the application processes incoming packets correctly.
             */
            virtual void RegisterHandlers() override;
            

    };
}

#endif