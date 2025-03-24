#ifndef FANET_CH_PROMO_H
#define FANET_CH_PROMO_H

#include "ns3/FANETHeader.h"
#include "ns3/packet.h"
#include "ns3/address.h"
#include "ns3/fanet-application.h"
#include "ns3/ipv4-address.h"

namespace ns3
{
    class ClusterNodeApp;
    class GDTApp;
    class CHPromoManager
    {
        private:
            bool m_isCH;
            Ipv4Address m_gdtIp;

        public:

            CHPromoManager();
        
            virtual ~CHPromoManager();

            void Setup(Ipv4Address gdtIp);

            /// @brief Getter method to obtain the cluster head status of the node
            bool GetCHStatus();

            /**
             * @brief Notifies the GDT (Global Decision Table) about the node's cluster head (CH) status change.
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
             * @brief Handles a received cluster head promotion (CH_PROMO) message.
             * 
             * This function extracts the message content from the packet and determines whether the node should 
             * promote itself to a cluster head or step down. It updates the node's cluster head status accordingly.
             * 
             * @param header Pointer to the FANET packet header.
             * @param packet Pointer to the received packet.
             * @param from   Address of the sender.
             */
            void HandleCHPromo(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            void PrintCHTable(Ptr<GDTApp>);
    };
}

#endif