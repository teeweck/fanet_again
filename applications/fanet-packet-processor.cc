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

    void FANETPacketProcessor::ProcessNextPacket()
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

        // Use the dynamically registered handlers
        switch (header.GetType())
        {
            case HELLO:
                ProcessHelloPacket(&header, packet, addr);
                break;
            case DATA:
                ProcessDataPacket(&header, packet, addr);
                break;
            case REQUEST:
                ProcessRequestPacket(&header, packet, addr);
                break;
            case RESPONSE:
                ProcessResponsePacket(&header, packet, addr);
                break;
            default:
                NS_LOG_WARN("Unknown packet type received!");
                return;
        }

        if (!m_packetQueue.empty()) {
            Simulator::ScheduleNow(&FANETPacketProcessor::ProcessNextPacket, this);
        }
    }

    void FANETPacketProcessor::RegisterHandler(PacketType type, ServiceType service, std::function<void(FANETHeader*, Ptr<Packet>, Address)> handler)
    {
        switch (service)
        {
            case HELLO:
                helloServiceHandlers[type] = handler;
                break;
            case DATA:
                dataServiceHandlers[type] = handler;
                break;
            case REQUEST:
                requestServiceHandlers[type] = handler;
                break;
            case RESPONSE:
                responseServiceHandlers[type] = handler;
                break;
            default:
                NS_LOG_WARN("Unknown service type for handler registration");
        }
    }

    void FANETPacketProcessor::ProcessHelloPacket(FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        auto it = helloServiceHandlers.find(header->GetService());
        if (it != helloServiceHandlers.end()) {
            it->second(header, packet, from);  
        } else {
            NS_LOG_DEBUG("No Hello handler registered for service type: " << header->GetService());
        }
    }

    void FANETPacketProcessor::ProcessDataPacket(FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        auto it = dataServiceHandlers.find(header->GetService());
        if (it != dataServiceHandlers.end()) {
            it->second(header, packet, from);
        } else {
            NS_LOG_DEBUG("No Data handler registered for service type: " << header->GetService());
        }
    }

    void FANETPacketProcessor::ProcessRequestPacket(FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        auto it = requestServiceHandlers.find(header->GetService());
        if (it != requestServiceHandlers.end()) {
            it->second(header, packet, from);
        } else {
            NS_LOG_DEBUG("No Request handler registered for service type: " << header->GetService());
        }
    }

    void FANETPacketProcessor::ProcessResponsePacket(FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        auto it = responseServiceHandlers.find(header->GetService());
        if (it != responseServiceHandlers.end()) {
            it->second(header, packet, from);
        } else {
            NS_LOG_DEBUG("No Response handler registered for service type: " << header->GetService());
        }
    }
}