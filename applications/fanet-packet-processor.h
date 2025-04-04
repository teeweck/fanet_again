#ifndef FANET_PACKET_PROCESSOR_H
#define FANET_PACKET_PROCESSOR_H

#include <queue>
#include <unordered_map>
#include <functional>
#include "ns3/packet.h"
#include "ns3/FANETHeader.h"
#include "ns3/object.h"

namespace ns3
{
    class FANETPacketProcessor : public ns3::Object
    {
        public:
            static TypeId GetTypeId();
            FANETPacketProcessor();
            virtual ~FANETPacketProcessor();
            uint32_t m_procDelay; 
            uint32_t m_sendDelay;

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
            void ProcessNextPacket(std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers); 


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
            void RegisterHandler(
                std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
                PacketType type, 
                ServiceType service, 
                std::function<void(FANETHeader*, Ptr<Packet>, Address)> handler);

        private:
            /// @brief Queue to store received packets for processing
            std::queue<Ptr<Packet>> m_packetQueue;
            /// @brief  Queue to store sender addresses associated with received packets
            std::queue<Address> m_addressQueue;    

            
      

            void ProcessPacket(
                std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
                FANETHeader* header, Ptr<Packet> packet, Address from);
     
    };
}

#endif