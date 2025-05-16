#ifndef CLUSTER_NODE_PROMOTION_APP_H
#define CLUSTER_NODE_PROMOTION_APP_H

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/applications-module.h"
#include "ns3/FANETHeader.h"
#include "ns3/fanet-application.h"
#include "ns3/fanet-ch-promo.h"

#define GDT_CLUSTER 9999

namespace ns3
{

    /**
     * @brief Represents the information of a contactable node in the cluster
     */
    typedef struct _ContactableNodesInfo {

        /// @brief Unique identifier of the contactable node
        uint32_t nodeId;

        /// @brief Ipv4Address of the contactable node
        Ipv4Address addr;
        
    } ContactableNodesInfo;

    /**
     * @class ClusterNodeApp
     * @brief Application to be installed on cluster nodes.
     * 
     * @details 
     * This application provides methods to obtain information about the clusters, 
     * as well as the nodes it can contact, including other cluster nodes and the Ground Data Terminal (GDT).
     * 
     * Inherits from the FANETApplication class.
     */
    class ClusterNodeApp : public FANETApplication
    {
        public:

            /**
             * @brief Constructor for ClusterNodeApp
             * 
             * @details
             * Initialises m_isClusterHead to false.
             * Inititialises m_clusterBaseIp to 0.0.0.0.
             */
            ClusterNodeApp();

            /**
             * @brief Destructor for ClusterNodeApp
             * 
             * @details
             * Closes the m_socket if its open
             */
            virtual ~ClusterNodeApp();

            /**
             * @brief Configures the application with GDT IP, port, and cluster information.
             * 
             * @param gdtIp IP address of the GDT.
             * @param clusterNodes NodeContainer holding the nodes in the cluster this node belongs to.
             * @param clusterInterfaces Ipv4InterfaceContainer with interfaces of the devices used for intra-cluster communication.
             * @param port Port number used for communication.
             * @param clusterIndex Index of the cluster.
             * @param clusterBaseIP Base IP used to assign addresses to devices for intra-cluster communication.
             * 
             * @details
             * Initialise the values of m_destAddr, m_gdt, m_port, m_clusterIndex, and m_clusterBaseIP.
             * Populate m_addressBook vector with ContactableNodesInfo of GDT and the cluster nodes of the cluster this node belongs to.
             * Setup the chPromoManager using gdtIp
             */
            void SetUp(Ipv4Address gdtIp, NodeContainer clusterNodes, Ipv4InterfaceContainer clusterInterfaces, uint16_t port, uint32_t clusterIndex, Ipv4Address clusterBaseIP);

            /// @brief Enable NS_LOG_INFO for this component
            static void EnableInfoLog();

            /// @brief Enable NS_LOG_DEBUG for this component
            static void EnableDebugLog();

            /// @brief Getter method to get the cluster index of the node the application is installed in
            uint32_t GetClusterIndex();

            /// @brief Getter method to get the cluster interface base ip of the node the application is installed in   
            Ipv4Address GetClusterBaseIP();

            /// @brief Getter method to get the cluster interface broadcast ip of the node the application is installed in  
            Ipv4Address GetClusterBroadcastIP();

            /// @brief Getter method to get the common GDT interface IP
            Ipv4Address GetGdtIp();

            /// @brief Prints out the address book that was populated during the Setup method call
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