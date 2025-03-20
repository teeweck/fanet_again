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

namespace ns3
{
    class FANETApplication : public Application  // Inherit from ns3::Application
    {
        public:

            //static TypeId GetTypeId();

            FANETApplication();
            virtual ~FANETApplication();

            FANETPacketProcessor packetProcessor;
            std::unique_ptr<PLRManager> m_plrManager;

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

        protected:
            /// @brief unordered map to store hello service-handler key-value pairs
            std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>> helloServiceHandlers;
            /// @brief unordered map to store data service-handler key-value pairs
            std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>> dataServiceHandlers;
            /// @brief unordered map to store request service-handler key-value pairs
            std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>> requestServiceHandlers;
            /// @brief unordered map to store response service-handler key-value pairs
            std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>> responseServiceHandlers;

            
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

            void HandleRead(Ptr<Socket> socket);

            virtual void DoInitialize() override;
            
    };
}

#endif
