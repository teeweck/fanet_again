#include "gdt-app.h"
#include "ns3/fanet-communication.h"
#include "ns3/FANETAddressHelper.h"

namespace ns3 
{
    NS_LOG_COMPONENT_DEFINE("GDTApp");

    GDTApp::GDTApp()
    {
    }

    GDTApp::~GDTApp()
    {
        if (m_socket)
        {
            m_socket->Close();
            m_socket = nullptr;
        }
    }

    void GDTApp::SetPort(uint16_t port)
    {
        m_port = port;
    }

    void GDTApp::StartApplication()
    {
        NS_LOG_DEBUG("GDT App started on GDT");
        //Simulator::Schedule(Seconds(19), &GDTApp::PrintCHTable, this);
    }

    void GDTApp::StopApplication()
    {
        if (m_socket) 
        {
            m_socket->Close();
            m_socket = nullptr;
        }
    }

    void GDTApp::DoInitialize()
    {
        if (!m_socket)
        {
            RegisterHandlers();
        }

        FANETApplication::DoInitialize();
    }

    void GDTApp::RegisterHandlers()
    {
        FANETApplication::RegisterHandlers();

        //packetProcessor.RegisterHandler(HELLO, CH_PROMO, [this] (FANETHeader* header, Ptr<Packet> packet, Address from ) { HandleCHPromo(header, packet, from); }); 
        packetProcessor->RegisterHandler(serviceHandlers, HELLO, CH_PROMO, [this] (FANETHeader* header, Ptr<Packet> packet, Address from) { chPromoManager.HandleCHPromo(this, header, packet, from); });
        
    }

    void GDTApp::SendPacketToClusterHeads(Ptr<Packet> packet)
    { 
        for (size_t i = 0; i < CHAddresses.size(); i++)
        {
            Ptr<FANETApplication> app = DynamicCast<FANETApplication>(Ptr<Object>(this));

            FANETCommunication::SendPacket(app, packet, CHAddresses[i]);
        }
    }

    void GDTApp::PrintCHTable()
    {
        std::cout << "=== Cluster Head Table ===" << std::endl;

        for (size_t i = 0; i < CHAddresses.size(); i++)
        {
            std::cout << "Cluster " << i << " → CH Node " << FANETAddressHelper::GetNodeIdFromIpv4(CHAddresses[i]) << std::endl;
        }
    }

    void GDTApp::EnableInfoLog()
    {
        LogComponentEnable("GDTApp", LOG_LEVEL_INFO);
        LogComponentDisable("GDTApp", LOG_LEVEL_DEBUG);
        //LogComponentEnable("GdtChPromo", LOG_LEVEL_INFO);
        LogComponentEnable("CHPromoManager", LOG_LEVEL_INFO);
    }

    void GDTApp::EnableDebugLog()
    {
        LogComponentEnable("GDTApp", LOG_LEVEL_DEBUG);
        //LogComponentEnable("GdtChPromo", LOG_LEVEL_DEBUG);
        LogComponentEnable("CHPromoManager", LOG_LEVEL_DEBUG);
    }
}