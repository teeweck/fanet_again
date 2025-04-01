#ifndef FANET_APPLICATION_H
#define FANET_APPLICATION_H

#include "ns3/application.h"
#include "ns3/socket.h"
#include "ns3/ipv4-address.h"
#include "ns3/packet.h"
#include "ns3/FANETHeader.h"
#include <queue>
#include <unordered_map>
#include <functional>
#include "ns3/fanet-plr.h"
#include "ns3/fanet-packet-processor.h"
#include "ns3/fanet-ch-promo.h"
#include "ns3/fanet-latency.h"
#include "ns3/fanet-rssi.h"
#include "ns3/fanet-congestion.h"


namespace ns3
{
    class LatencyManager;
    class RSSIManager;
    class CongestionManager;
    class FANETApplication : public Application  
    {
        public:
            /// @brief FANETApplication constructor
            FANETApplication();

            /// @brief FANETApplication destructor
            virtual ~FANETApplication();

            /// @class FANETPacketProcessor
            /// @brief Handles packet processing logic for the application, including queuing, 
            ///        and dispatching packets to appropriate handlers.
            FANETPacketProcessor packetProcessor;

            CHPromoManager chPromoManager;

            Ptr<RSSIManager> m_rssiManager;

            Ptr<LatencyManager> m_latencyManager;

            Ptr<CongestionManager> m_congestionManager;

            /// @brief Manages the Packet Loss Ratio (PLR) service provided by the application.
            /// @details Responsible for handling PLR-related tasks, such as packet loss ratio
            ///          from device to device/cluster/network 
            std::unique_ptr<PLRManager> m_plrManager;

            /// @brief Stores dynamically registered service handlers for processing different types of FANET packets.
            /// @details The outer map key represents the service type, while the inner map key represents 
            ///          the specific packet type. Each entry maps to a function that processes the packet.
            std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> serviceHandlers;

            /**
             * @brief Sets the destination IPv4 address.
             * 
             * This function updates the destination address used for communication.
             * 
             * @param destAddr The IPv4 address to be set as the destination.
             */
            void SetDestAddr(Ipv4Address destAddr);

            /**
             * @brief Sets the communication port.
             * 
             * This function assigns the specified port number for communication.
             * 
             * @param port The port number to be set.
             */
            void SetPort(uint16_t port);

            /**
             * @brief Retrieves the socket instance.
             * 
             * This function returns the socket used for communication.
             * 
             * @return A pointer to the socket.
             */
            Ptr<Socket> GetSocket();

            /**
             * @brief Retrieves the destination IPv4 address.
             * 
             * This function returns the currently set destination address.
             * 
             * @return The destination IPv4 address.
             */
            Ipv4Address GetDestAddr();

            /**
             * @brief Retrieves the communication port.
             * 
             * This function returns the currently assigned port number.
             * 
             * @return The port number.
             */
            uint16_t GetPort();

            virtual void EnableInfoLog();
            virtual void EnableDebugLog();

            FANETHeader CreateHeader(PacketType type, ServiceType service, Ipv4Address destAddress);

        protected:
            /**
             * @brief Starts the application.
             * 
             * This is a pure virtual function that must be implemented by derived classes. 
             * It initializes and starts the necessary components for the application.
             */    
            virtual void StartApplication() override = 0; 


            /**
             * @brief Stops the application.
             * 
             * This is a pure virtual function that must be implemented by derived classes. 
             * It handles cleanup and stops the application gracefully.
             */
            virtual void StopApplication() override = 0;  

            /**
             * @brief Registers packet handlers.
             * 
             * This is a pure virtual function that must be implemented by derived classes. 
             * It sets up the appropriate handlers for processing different types of packets.
             */
            virtual void RegisterHandlers();

            /// @brief UDP socket for receiving and sending data
            Ptr<Socket> m_socket;
            /// @brief  Destination IP Address to send packets to
            Ipv4Address m_destAddr;
            /// @brief Port to listen to
            uint16_t m_port;


            /**
             * @brief Handles incoming data on the specified socket.
             * 
             * This function is triggered when data is received on the socket. It 
             * delegates packet processing to FANETCommunication::ReceivePacket().
             * 
             * @param socket The socket on which data was received.
             */
            void HandleRead(Ptr<Socket> socket);
            
            /**
             * @brief Initializes the FANET application.
             * 
             * This function sets up the UDP socket, binds it to the specified port, 
             * enables broadcast, and assigns a receive callback. It also sets the 
             * receive buffer size to 65536 bytes. Finally, it calls the base class 
             * DoInitialize() to ensure proper NS-3 application setup.
             */
            virtual void DoInitialize() override;
            
            
    };
}

#endif
