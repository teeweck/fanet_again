#ifndef FANET_PACKET_PROCESSOR_H
#define FANET_PACKET_PROCESSOR_H

#include <queue>
#include <unordered_map>
#include <functional>
#include "ns3/packet.h"
#include "ns3/FANETHeader.h"

namespace ns3
{
    class FANETPacketProcessor
    {
        public:
            FANETPacketProcessor();
            virtual ~FANETPacketProcessor();

            /**
             * @brief Retrieves the packet queue.
             * 
             * This function returns a reference to the queue holding packets to be processed.
             * 
             * @return A reference to the packet queue.
             */
            std::queue<Ptr<Packet>>& GetPacketQueue();

            /**
             * @brief Retrieves the address queue.
             * 
             * This function returns a reference to the queue holding addresses associated with packets.
             * 
             * @return A reference to the address queue.
             */
            std::queue<Address>& GetAddressQueue();

            /**
             * @brief Processes the next packet in the queue.
             * 
             * This function retrieves and processes the next packet from the packet queue.
             * It removes the packet from the queue, extracts its header, and dispatches it 
             * to the appropriate handler based on the packet type (HELLO, DATA, REQUEST, RESPONSE).
             * If the queue is not empty after processing, it schedules the next packet for processing.
             */
            void ProcessNextPacket(); 


            /**
             * @brief Registers a packet handler for a specific service type.
             * 
             * This method allows dynamic registration of packet handlers for different service types, 
             * enabling flexible handling of various packet types within the FANET communication system.
             * 
             * @param type The packet type to associate with the handler.
             * @param service The service type (DATA_SERVICE, REQUEST_SERVICE, RESPONSE_SERVICE) for which the handler is registered.
             * @param handler The function to be called when a packet of the given type and service is received.
             */
            void RegisterHandler(PacketType type, ServiceType service, std::function<void(FANETHeader*, Ptr<Packet>, Address)> handler);

        protected:
            /// @brief Queue to store received packets for processing
            std::queue<Ptr<Packet>> m_packetQueue;
            /// @brief  Queue to store sender addresses associated with received packets
            std::queue<Address> m_addressQueue;     
            /// @brief unordered map to store hello service-handler key-value pairs
            std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>> helloServiceHandlers;
            /// @brief unordered map to store data service-handler key-value pairs
            std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>> dataServiceHandlers;
            /// @brief unordered map to store request service-handler key-value pairs
            std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>> requestServiceHandlers;
            /// @brief unordered map to store response service-handler key-value pairs
            std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>> responseServiceHandlers;      

            /**
             * @brief Processes a received Hello packet.
             * 
             * This function looks up the corresponding service handler for the given Hello packet
             * based on the service type in the FANETHeader. If a handler is found, it is invoked;
             * otherwise, a log message is printed indicating that no handler is registered.
             * 
             * @param header Pointer to the FANETHeader containing packet metadata.
             * @param packet Pointer to the received packet.
             */
            void ProcessHelloPacket(FANETHeader* header, Ptr<Packet> packet, Address from);

            /**
             * @brief Processes a received Data packet.
             * 
             * This function checks the data service handlers for a corresponding handler
             * based on the service type in the FANETHeader. If a handler is found, it is invoked;
             * otherwise, a log message is printed.
             * 
             * @param header Pointer to the FANETHeader containing packet metadata.
             * @param packet Pointer to the received packet.
             */
            void ProcessDataPacket(FANETHeader* header, Ptr<Packet> packet, Address from);


            /**
             * @brief Processes a received Request packet.
             * 
             * This function looks up the appropriate request service handler based on the 
             * service type in the FANETHeader. If a handler exists, it is executed; otherwise,
             * a log message is printed indicating that no handler is registered.
             * 
             * @param header Pointer to the FANETHeader containing packet metadata.
             * @param packet Pointer to the received packet.
             */
            void ProcessRequestPacket(FANETHeader* header, Ptr<Packet> packet, Address from);

            /**
             * @brief Processes a received Response packet.
             * 
             * This function checks if a corresponding response service handler exists
             * for the given service type in the FANETHeader. If a handler is registered,
             * it is invoked; otherwise, a log message is generated.
             * 
             * @param header Pointer to the FANETHeader containing packet metadata.
             * @param packet Pointer to the received packet.
             */
            void ProcessResponsePacket(FANETHeader* header, Ptr<Packet> packet, Address from);    
    };
}

#endif