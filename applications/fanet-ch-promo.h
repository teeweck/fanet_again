#ifndef FANET_CH_PROMO_H
#define FANET_CH_PROMO_H

#include "ns3/FANETHeader.h"
#include "ns3/packet.h"
#include "ns3/address.h"
#include "ns3/ipv4-address.h"

namespace ns3
{
    class FANETApplication;
    class ClusterNodeApp;
    class GDTApp;

    /// @brief Class that manages the sending and receving CH Promotion notifications
    class CHPromoManager
    {
        private:
            /// @brief Boolean to indicate whether ClusterNode is a Cluster Head or not
            bool m_isCH;

        public:

            /// @brief Constructor of CHPromoManager
            CHPromoManager();
        
            /// @brief Destructor of CHPromoManager
            virtual ~CHPromoManager();

            /// @brief Getter method to obtain the cluster head status of the node
            bool GetCHStatus();

            /**
             * @brief Notifies the GDT (Ground Data Terminal) about the node's cluster head (CH) status change.
             * 
             * If the node is promoted to a cluster head, it schedules a message to notify the GDT.
             * Otherwise, it logs a message indicating that the node has been demoted.
             * 
             * @param isCH True if the node is becoming a cluster head, false if it is being demoted.
             */
            void NotifyGDT(Ptr<ClusterNodeApp> app, bool isCH);

            /**
             * @brief Sends a notification message to the GDT about the node's promotion to a cluster head.
             * 
             * This function constructs a FANET header with cluster and node information, creates a message packet, 
             * and sends it using FANETCommunication::SendPacket(). If the transmission is successful, a log entry 
             * is created with the current simulation time.
             */
            void SendNotifyGdtMessage(Ptr<ClusterNodeApp>);

            /**
             * @brief Handles a CH_PROMO packet type packet.
             * 
             * If cluster node, update the change in CH status and notify the GDT
             * If GDT, log out the change in CH status of the cluster node
             * 
             * @param header Pointer to the FANET packet header.
             * @param packet Pointer to the received packet.
             * @param from   Address of the sender.
             */
            void HandleCHPromo(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
    };
}

#endif