#ifndef CLUSTER_NODE_PROMOTION_APP_H
#define CLUSTER_NODE_PROMOTION_APP_H

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/applications-module.h"
#include "ns3/FANETHeader.h"
#include "ns3/fanet-application.h"

namespace ns3
{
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

            

            /**
             * @brief Configures the application with GDT IP, port and cluster Index
             * @param gdtIp The IP address of the GDT
             * @param port The port number used for communication
             * @param clusterIndex The index of the cluster
             */
            void SetUp(Ipv4Address gdtIp, uint16_t port, uint32_t clusterIndex, Ipv4Address clusterBaseIP);

            /**
             * @brief Notifies the GDT (Global Decision Table) about the node's cluster head (CH) status change.
             * 
             * If the node is promoted to a cluster head, it schedules a message to notify the GDT.
             * Otherwise, it logs a message indicating that the node has been demoted.
             * 
             * @param isCH True if the node is becoming a cluster head, false if it is being demoted.
             */
            void NotifyGDT(bool isCH);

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

            /// @brief Getter method to obtain the cluster head status of the node
            bool GetCHStatus();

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
             * @brief Sends a notification message to the GDT about the node's promotion to a cluster head.
             * 
             * This function constructs a FANET header with cluster and node information, creates a message packet, 
             * and sends it using FANETCommunication::SendPacket(). If the transmission is successful, a log entry 
             * is created with the current simulation time.
             */
            void SendNotifyGdtMessage();

            /**
             * @brief Registers packet handlers for different FANET services.
             * 
             * This method overrides the base class implementation to register service-specific handlers,
             * ensuring the application processes incoming packets correctly.
             */
            virtual void RegisterHandlers() override;
            
            /**
             * @brief Handles a received cluster head promotion (CH_PROMO) message.
             * 
             * This function extracts the message content from the packet and determines whether the node should 
             * promote itself to a cluster head or step down. It updates the node's cluster head status accordingly.
             * 
             * @param header Pointer to the FANET packet header.
             * @param packet Pointer to the received packet.
             * @param from   Address of the sender.
             */
            void HandleCHPromo(FANETHeader* header, Ptr<Packet> packet, Address from);



    };
}

#endif