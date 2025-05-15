#ifndef GDT_APP_H
#define GDT_APP_H

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/applications-module.h"
#include <queue>

#include "ns3/fanet-application.h"
#include "ns3/FANETHeader.h"
#include "ns3/fanet-ch-promo.h"

namespace ns3 
{
    /**
     * @class GDTApp  
     * @brief An application that manages the operations in a GDT
     * 
     * @details
     * This application provide the method for a GDT to send packets to all the cluster heads
     */
    class GDTApp : public FANETApplication
    {
        public:
            /// @brief Constructor of GDTApp
            GDTApp();

            /**
             * @brief Destructor for GDTApp
             * 
             * @details
             * Closes the m_socket if its open
             */
            ~GDTApp();

            /// @brief 
            std::vector<Ipv4Address> CHAddresses;

            /**
             * @brief Configure the application with the port number to listen to
             * @param the port number used for communication
             */
            void SetPort(uint16_t port);

            /// @brief Enable NS_LOG_INFO for this component
            void EnableInfoLog();
            
            /// @brief Enable NS_LOG_DEBUG for this component
            void EnableDebugLog();

            /// @brief Sends the packet to all the current cluster heads
            /// @param packet Packet to send
            void SendPacketToClusterHeads(Ptr<Packet> packet);

            /// @brief Prints out all the current cluster heads
            void PrintCHTable();


        private:

            /// @brief Starts the application
            virtual void StartApplication() override;
            
            /// @brief Stop the application and close the socket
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