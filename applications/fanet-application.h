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
#include "ns3/fanet-packet-processor.h"
#include "ns3/fanet-ch-promo.h"


namespace ns3
{
    /// @brief Enum to distiguish the type of request
    enum class RequestType {
        NETSTAT_UPDATE,
        NETSTAT_QUERY
    };

    /// @brief Enum to signify the status of the request
    enum class RequestStatus {
        IN_PROGRESS,
        COMPLETED,
        FAILED
    };
    
    /// @brief Structure to store information regarding a request
    typedef struct _RequestEvent {

        /// @brief Event ID of the scheduled timeout if the request is not fulfilled
        EventId timeoutEvent;
        
        /// @brief Type of the request
        RequestType type;

        /// @brief Current status of the request
        RequestStatus status;

        /// @brief Number of times this request has timed out and been resent
        uint32_t retryCount = 0;

        /// @brief Unique ID assigned to this request
        uint64_t requestId;
    } RequestEvent;

    class NetworkStatisticManager;

    ///
    class FANETApplication : public Application  
    {
        public:
        
            /// @brief Handles packet processing logic for the application, including queuing, 
            ///        and dispatching packets to appropriate handlers.
            Ptr<FANETPacketProcessor> packetProcessor;

            /// @brief Stores dynamically registered service handlers for processing different types of FANET packets.
            /// @details The outer map key represents the service type, while the inner map key represents 
            ///          the specific packet type. Each entry maps to a function that processes the packet.
            std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> serviceHandlers;

            /// @brief Handles the network statistic collection and querying
            Ptr<NetworkStatisticManager> netStatManager;

            /// @brief Handles cluster promotion notification logic
            CHPromoManager chPromoManager;

            /// @brief FANETApplication constructor
            /// @details Creates the FANETPacketProcessor and NetworkStatisticManager objects
            FANETApplication();

            /// @brief FANETApplication destructor
            virtual ~FANETApplication();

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

            /// @brief Enables NS3 log level INFO for this component
            static void EnableInfoLog();

            /// @brief Enables NS3 log level DEBUG for this component
            static void EnableDebugLog();

            /**
             * @brief Creates a FANETHeader with the specified configuration.
             * 
             * This function constructs a FANETHeader using the provided packet type, 
             * service type, and destination address. If the destination address indicates 
             * a network-wide broadcast, the IsBroadcast field will be set, also if the node is 
             * a GDT, set the IsBroadcastForwarding field to be true
             * 
             * @param type The packet type of the header to create.
             * @param service The service type associated with the packet.
             * @param destAddress The destination IPv4 address used to determine if the 
             *                    packet is intended for a network-wide broadcast.
             * 
             * @return A FANETHeader configured with the given parameters.
             */
            FANETHeader CreateHeader(PacketType type, ServiceType service, Ipv4Address destAddress);

        protected:

            /// @brief UDP socket for receiving and sending data
            Ptr<Socket> m_socket;
            /// @brief  Destination IP Address to send packets to
            Ipv4Address m_destAddr;
            /// @brief Port to listen to
            uint16_t m_port;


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