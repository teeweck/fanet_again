#include "fanet-communication.h"
#include "ns3/core-module.h"
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"
#include "ns3/FANETHeader.h"


#include <functional>

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETCommunication");

    int FANETCommunication::SendPacket(Ptr<FANETApplication> app, Ptr<Packet> packet, Ipv4Address destAddr)
    {
        if (!app->GetSocket())
        {
            NS_LOG_ERROR("Socket is NULL");
            return -1;
        }

        FANETHeader header;
        packet->PeekHeader(header);
        ServiceType service = header.GetService();
        PacketType type = header.GetType();

        switch (service)
        {
            case ServiceType::PLR: {
                byteTracker.PLRDataBytes.AddBytes(packet->GetSize());
                break;
            }

            case ServiceType::PLR_UPDATE: {
                if (type == PacketType::REQUEST)
                    byteTracker.PLRUpdateReqBytes.AddBytes(packet->GetSize());
                else
                    byteTracker.PLRUpdateResBytes.AddBytes(packet->GetSize());
                break;
            }

            case ServiceType::PLR_QUERY: {
                if (type == PacketType::REQUEST)
                    byteTracker.PLRUpdateReqBytes.AddBytes(packet->GetSize());
                else
                    byteTracker.PLRUpdateResBytes.AddBytes(packet->GetSize());
                break;
            }

            case ServiceType::LATENCY_UPDATE: {
                if (type == PacketType::REQUEST)
                    byteTracker.LatencyUpdateReqBytes.AddBytes(packet->GetSize());
                else
                    byteTracker.LatencyUpdateResBytes.AddBytes(packet->GetSize());
                break;
            }

            case ServiceType::LATENCY_QUERY: {
                if (type == PacketType::REQUEST)
                    byteTracker.LatencyQueryResBytes.AddBytes(packet->GetSize());
                else
                    byteTracker.LatencyQueryResBytes.AddBytes(packet->GetSize());
                break;
            }

            case ServiceType::RSSI_QUERY: {
                if (type == PacketType::REQUEST)
                    byteTracker.RSSIQueryReqBytes.AddBytes(packet->GetSize());
                else
                    byteTracker.RSSIQueryResBytes.AddBytes(packet->GetSize());
                break;
            }

            case ServiceType::CONGESTION_QUERY: {
                if (type == PacketType::REQUEST)
                    byteTracker.CongestionQueryReqBytes.AddBytes(packet->GetSize());
                else
                    byteTracker.CongestionQueryResBytes.AddBytes(packet->GetSize());
                break;
            }

            case ServiceType::NETSTAT_QUERY: {
                if (type == PacketType::REQUEST)
                    byteTracker.NetstatQueryReqBytes.AddBytes(packet->GetSize());
                else
                    byteTracker.NetstatQueryResBytes.AddBytes(packet->GetSize());
                break;
            }

            default: {
                break;
            }

        }

        Ptr<Socket> socket = app->GetSocket();
        socket->Connect(InetSocketAddress(destAddr, app->GetPort()));
        int sentBytes = socket->Send(packet);
        
        // Simulator::Schedule(MicroSeconds(app->packetProcessor->m_sendDelay), [app, destAddr, packet](){
        //         Ptr<Socket> socket = app->GetSocket();
        //         socket->Connect(InetSocketAddress(destAddr, app->GetPort()));
        //         int bytesSent = socket->Send(packet);
        //         if (bytesSent > 0)
        //             NS_LOG_DEBUG("Packet Sent");
        //         else
        //             NS_LOG_DEBUG("Failed to send packet");

        //         NS_LOG_UNCOND(bytesSent);
        //     });

        return sentBytes;
    }

    void FANETCommunication::ReceivePacket(Ptr<FANETApplication> app, Ptr<Socket> socket)
    {
        std::queue<Ptr<Packet>>& packetQueue = app->packetProcessor->GetPacketQueue();
        std::queue<Address>& addressQueue = app->packetProcessor->GetAddressQueue();

        Ptr<Packet> packet;
        Address from;

        while ((packet = socket->RecvFrom(from)))
        {
            NS_LOG_DEBUG("At time " << Simulator::Now().GetSeconds() << " Node " << app->GetNode()->GetId() << " received a packet of size " << packet->GetSize());
            packetQueue.push(packet);
            addressQueue.push(from);
        }

        if (!packetQueue.empty())
            Simulator::Schedule(MicroSeconds(app->packetProcessor->m_procDelay), [app](){
              app->packetProcessor->ProcessNextPacket(app->serviceHandlers);  
            });
    }

    bool FANETCommunication::HasReceivedNetworkBroadcast(Ptr<FANETApplication> app, FANETHeader* header)
    {
        // if the application is GDTApp, check if the packet have past through the gdt before
        // if the packet have past through before perform no further actions
        if (Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(app))
            if (header->GetIsBroadcastForwarding()) return true;
        // if the application is ClusterNodeApp,
        if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app))
        {
            // check if this packet is forwarding a broadcast and if the sender of the broadcast came from a node in the same cluster
            // if both conditions holds, it means that this cluster have already received the broadcast locally and do not need to receive it again
            if (header->GetIsBroadcastForwarding() && header->GetClusterId() == clusterNodeApp->GetClusterIndex()) return true;
        }


        return false;
    }

    void FANETCommunication::HandleNetworkBroadcast(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        // if not a network broadcast no further action is required
        if (!header->GetIsBroadcast()) return;
        // if app is an GDTApp set the BroadcastFowarding flag to true
        if (Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(app))
        {
            header->SetIsBroadcastForwarding(true); 
            //header->SetBroadcastFrom(InetSocketAddress::ConvertFrom(from).GetIpv4());
            //NS_LOG_UNCOND("Broacasting...");
        }
            
        // if GDTApp, it forward the broadcast to all the cluster heads by broadcasting
        // if ClusterNodeApp and the node is a cluster head, execute the broadcast in its cluster
        if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app)){
            if (!clusterNodeApp->chPromoManager.GetCHStatus()) return;
            else 
            {
                if (!header->GetIsBroadcastForwarding())
                {
                    //header->SetIsBroadcastForwarding(true);
                    //header->SetBroadcastFrom(InetSocketAddress::ConvertFrom(from).GetIpv4());
                    packet->AddHeader(*header);
                    SendPacket(app, packet, clusterNodeApp->GetGdtIp());
                    return;
                }
            }
        }
        packet->AddHeader(*header);
        SendPacket(app, packet, Ipv4Address("255.255.255.255"));
    }

}