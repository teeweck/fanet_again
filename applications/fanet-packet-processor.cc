#include "fanet-packet-processor.h"
#include "ns3/simulator.h"
#include "ns3/uinteger.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETPacketProcessor");

    TypeId FANETPacketProcessor::GetTypeId()
    {
        static TypeId tid = 
            TypeId("FANETPacketProcessor")
            .SetParent<ns3::Object>()
            .AddConstructor<FANETPacketProcessor>()
            .AddAttribute(  "pktProcDelay",
                            "Delay between processing of each packet in microseconds",
                            UintegerValue(0),
                            MakeUintegerAccessor(&FANETPacketProcessor::m_procDelay),
                            MakeUintegerChecker<uint32_t>())
            .AddAttribute(  "pktSendDelay",
                            "Delay between sending of each packet in microseconds",
                            UintegerValue(0),
                            MakeUintegerAccessor(&FANETPacketProcessor::m_sendDelay),
                            MakeUintegerChecker<uint32_t>());

        return tid;     
    }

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

        ProcessPacket(serviceHandlers, &header, packet, addr);

        // if (!m_packetQueue.empty()) {
        //     Simulator::Schedule(Seconds(m_procDelay), &FANETPacketProcessor::ProcessNextPacket, this, serviceHandlers);
        //     NS_LOG_UNCOND("Time" << Seconds(m_procDelay).As(Time::MS));
        // }
    }

    void FANETPacketProcessor::RegisterHandler(
        std::unordered_map<int, std::unordered_map<int, std::function<void(FANETHeader*, Ptr<Packet>, Address)>>> &serviceHandlers,
        PacketType type, ServiceType service, std::function<void(FANETHeader*, Ptr<Packet>, Address)> handler)
    {

        serviceHandlers[service][type] = handler;

    }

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