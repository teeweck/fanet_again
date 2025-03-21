#include "fanet-packet-processor.h"
#include "ns3/simulator.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETPacketProcessor");

    FANETPacketProcessor::FANETPacketProcessor()
    {

    }

    FANETPacketProcessor::~FANETPacketProcessor()
    {

    }

    std::queue<Ptr<Packet>>& FANETPacketProcessor::GetPacketQueue()
    {
        return m_packetQueue;
    }

    std::queue<Address>& FANETPacketProcessor::GetAddressQueue()
    {
        return m_addressQueue;
    }

    void FANETPacketProcessor::ProcessNextPacket(std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers)
    {
        if (m_packetQueue.empty())
            return;

        Ptr<Packet> packet = m_packetQueue.front();
        Address addr = m_addressQueue.front();
        m_packetQueue.pop();
        m_addressQueue.pop();

        FANETHeader header;

        if (!packet || packet->GetSize() == 0) {
            NS_LOG_WARN("Received an empty packet!");
            return;
        }

        if (!packet->PeekHeader(header)) {
            NS_LOG_WARN("Failed to extract FANETHeader!");
            return;
        }
        packet->RemoveHeader(header);

        // // Use the dynamically registered handlers
        // switch (header.GetType())
        // {
        //     // case HELLO:
        //     //     ProcessHelloPacket(&header, packet, addr);
        //     //     break;
        //     // case DATA:
        //     //     ProcessDataPacket(&header, packet, addr);
        //     //     break;
        //     // case REQUEST:
        //     //     ProcessRequestPacket(&header, packet, addr);
        //     //     break;
        //     // case RESPONSE:
        //     //     ProcessResponsePacket(&header, packet, addr);
        //     //     break;
        //     // default:
        //     //     NS_LOG_WARN("Unknown packet type received!");
        //     //     return;

            
        // }

        ProcessPacket(serviceHandlers, &header, packet, addr);

        if (!m_packetQueue.empty()) {
            Simulator::ScheduleNow(&FANETPacketProcessor::ProcessNextPacket, this, serviceHandlers);
        }
    }

    void FANETPacketProcessor::RegisterHandler(
        std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
        PacketType type, ServiceType service, std::function<void(FANETHeader*, Ptr<Packet>, Address)> handler)
    {

        serviceHandlers[service][type] = handler;
        // switch (service)
        // {
        //     case HELLO:
        //         helloServiceHandlers[type] = handler;
        //         break;
        //     case DATA:
        //         dataServiceHandlers[type] = handler;
        //         break;
        //     case REQUEST:
        //         requestServiceHandlers[type] = handler;
        //         break;
        //     case RESPONSE:
        //         responseServiceHandlers[type] = handler;
        //         break;
        //     default:
        //         NS_LOG_WARN("Unknown service type for handler registration");
        // }
    }

    // void FANETPacketProcessor::ProcessHelloPacket(
    //     std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
    //     FANETHeader* header, Ptr<Packet> packet, Address from)
    // {
    //     auto it = helloServiceHandlers.find(header->GetService());
    //     if (it != helloServiceHandlers.end()) {
    //         it->second(header, packet, from);  
    //     } else {
    //         NS_LOG_DEBUG("No Hello handler registered for service type: " << header->GetService());
    //     }
    // }

    // void FANETPacketProcessor::ProcessDataPacket(
    //     std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
    //     FANETHeader* header, Ptr<Packet> packet, Address from)
    // {
    //     auto it = dataServiceHandlers.find(header->GetService());
    //     if (it != dataServiceHandlers.end()) {
    //         it->second(header, packet, from);
    //     } else {
    //         NS_LOG_DEBUG("No Data handler registered for service type: " << header->GetService());
    //     }
    // }

    // void FANETPacketProcessor::ProcessRequestPacket(
    //     std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
    //     FANETHeader* header, Ptr<Packet> packet, Address from)
    // {
    //     auto it = requestServiceHandlers.find(header->GetService());
    //     if (it != requestServiceHandlers.end()) {
    //         it->second(header, packet, from);
    //     } else {
    //         NS_LOG_DEBUG("No Request handler registered for service type: " << header->GetService());
    //     }
    // }

    // void FANETPacketProcessor::ProcessResponsePacket(
    //     std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
    //     FANETHeader* header, Ptr<Packet> packet, Address from)
    // {


    // }


    void FANETPacketProcessor::ProcessPacket(
        std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
        FANETHeader* header, Ptr<Packet> packet, Address from
    )
    {
        auto serviceIt = serviceHandlers.find(header->GetService());
        if (serviceIt != serviceHandlers.end())
        {
            auto &packetTypeMap = serviceIt->second;
            auto packetTypeIt = packetTypeMap.find(header->GetType());
            if (packetTypeIt != packetTypeMap.end())
            {
                packetTypeIt->second(header, packet, from);
            }
            else 
            {
                NS_LOG_DEBUG("No Response handler registered for packet type: " << header->GetType());
            }
        }
        else 
        {
            NS_LOG_DEBUG("No Response handler registered for service type: " << header->GetService());
        }
    }
}