#include "fanet-communication.h"
#include "ns3/core-module.h"
#include "ns3/gdt-app.h"
#include "ns3/cluster-node-app.h"
#include "ns3/FANETHeader.h"


#include <functional>

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETCommunication");

    bool FANETCommunication::doCompressString = true;
    PLRTracker FANETCommunication::plrTracker;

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

        // if (doCompressString)
        // {
        //     if (type == PacketType::RESPONSE)
        //     {
        //         if (service == ServiceType::NETSTAT_QUERY)
        //         {
        //             // Remove the header before copying payload
        //             packet->RemoveHeader(header);

        //             // Copy payload into a string
        //             uint32_t packetSize = packet->GetSize();
        //             std::vector<uint8_t> buffer(packetSize);
        //             packet->CopyData(buffer.data(), packetSize);
        //             std::string data(buffer.begin(), buffer.end());

        //             // Compress the string
        //             std::string compressedData = CompressString(data);

        //             // Recreate the packet with compressed payload
        //             packet = Create<Packet>(reinterpret_cast<const uint8_t*>(compressedData.data()), compressedData.size());

        //             // Add the header back
        //             packet->AddHeader(header);
        //         }
        //     }
        // }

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
                {
                    byteTracker.PLRUpdateResBytes.AddBytes(packet->GetSize());
                    double plr;
                    FANETHeader header;
                    packet->RemoveHeader(header);
                    packet->CopyData(reinterpret_cast<uint8_t*>(&plr), sizeof(plr));
                    plrTracker.AddPLR(plr);
                    packet->AddHeader(header);
                }
                    
                break;
            }

            case ServiceType::PLR_QUERY: {
                if (type == PacketType::REQUEST)
                    byteTracker.PLRQueryReqBytes.AddBytes(packet->GetSize());
                else
                    byteTracker.PLRQueryResBytes.AddBytes(packet->GetSize());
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
                    byteTracker.LatencyQueryReqBytes.AddBytes(packet->GetSize());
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

            // FANETHeader header;
            // packet->PeekHeader(header);
            // PacketType type = header.GetType();
            // ServiceType service = header.GetService();

            // if (doCompressString)
            // {
            //     if (type == PacketType::RESPONSE)
            //     {
            //         if (service == ServiceType::NETSTAT_QUERY )
            //         {
            //             std::string compressedData;
            //             uint32_t packetSize = packet->GetSize();
            //             compressedData.resize(packetSize);
            //             packet->CopyData(reinterpret_cast<uint8_t*>(&compressedData[0]), packetSize);

            //             // Decompress
            //             std::string decompressedData;
            //             try {
            //                 decompressedData = DecompressString(compressedData);
            //             } catch (const std::exception& e) {
            //                 NS_LOG_ERROR("Decompression failed: " << e.what());
            //                 continue;  // Skip this packet
            //             }

            //             // Create new packet from decompressed data
            //             packet = Create<Packet>(
            //                 reinterpret_cast<const uint8_t*>(decompressedData.data()),
            //                 decompressedData.size());

            //             // Add the header back
            //             packet->AddHeader(header);
            //         }
            //     }
            // }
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

    std::string FANETCommunication::CompressString(const std::string& str, int level)
    {
        z_stream zs{};
        if (deflateInit(&zs, level) != Z_OK)
            throw std::runtime_error("deflateInit failed");

        zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(str.data()));
        zs.avail_in = str.size();

        int ret;
        char outbuffer[32768];
        std::string outstring;

        do {
            zs.next_out = reinterpret_cast<Bytef*>(outbuffer);
            zs.avail_out = sizeof(outbuffer);
            ret = deflate(&zs, Z_FINISH);
            outstring.append(outbuffer, sizeof(outbuffer) - zs.avail_out);
        } while (ret == Z_OK);

        deflateEnd(&zs);
        if (ret != Z_STREAM_END)
            throw std::runtime_error("Exception during zlib compression");

        return outstring;
    }

    std::string FANETCommunication::DecompressString(const std::string& str)
    {
        z_stream zs{};
        if (inflateInit(&zs) != Z_OK)
            throw std::runtime_error("inflateInit failed");

        zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(str.data()));
        zs.avail_in = str.size();

        int ret;
        char outbuffer[32768];
        std::string outstring;

        do {
            zs.next_out = reinterpret_cast<Bytef*>(outbuffer);
            zs.avail_out = sizeof(outbuffer);
            ret = inflate(&zs, 0);
            outstring.append(outbuffer, sizeof(outbuffer) - zs.avail_out);
        } while (ret == Z_OK);

        inflateEnd(&zs);
        if (ret != Z_STREAM_END)
            throw std::runtime_error("Exception during zlib decompression");

        return outstring;
    }

}