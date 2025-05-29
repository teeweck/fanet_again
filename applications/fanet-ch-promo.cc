#include "fanet-ch-promo.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"
#include "ns3/fanet-communication.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("CHPromoManager");

    CHPromoManager::CHPromoManager()
        : m_isCH(false)
    {

    }

    CHPromoManager::~CHPromoManager()
    {

    }

    bool CHPromoManager::GetCHStatus()
    {
        return m_isCH;
    }

    void CHPromoManager::NotifyGDT(Ptr<ClusterNodeApp> app, bool isCH)
    {
        // Update the status of the cluster node
        m_isCH = isCH;

        // if there is a cluster head promotion send the notification of the promotion to GDT
        if (isCH) Simulator::ScheduleNow(&CHPromoManager::SendNotifyGdtMessage, this, app);
        else NS_LOG_DEBUG("Node " << app->GetNode()->GetId() << " demoted back to CH");
    }

    void CHPromoManager::SendNotifyGdtMessage(Ptr<ClusterNodeApp> app)
    {
        // Creation of header
        FANETHeader header;
        header.SetType(HELLO);
        header.SetClusterId(app->GetClusterIndex());
        header.SetNodeId(app->GetNode()->GetId());
        header.SetService(CH_PROMO);

        // Adding the promotion message and header into the packet
        std::ostringstream message;
        message << "PROMOTED";
        Ptr<Packet> packet = Create<Packet>((uint8_t*) message.str().c_str(), message.str().length());
        packet->AddHeader(header);

        // Send the Promotion Notification to GDT
        if (FANETCommunication::SendPacket(app, packet, app->GetGdtIp()) > 0)
        {
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
                << " Cluster " << app->GetClusterIndex()
                << " Node " << app->GetNode()->GetId() 
                << " scheduled to notify GDT of its promotion to CH");        
        }
        else
        {
            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() 
                << " Cluster " << app->GetClusterIndex() 
                << " Node " << app->GetNode()->GetId()
                << " failed to notify GDT of its promotion to CH");     
        }
    }

    void CHPromoManager::HandleCHPromo(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {
        
        uint8_t buffer[128] = {0};
        packet->CopyData(buffer, packet->GetSize());
        std::string msg((char*)buffer);

        // Handles the message sent by lower levels to the application to indicate the change of CH status
        if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(app))
        {
            NS_LOG_DEBUG("Node " << clusterNodeApp->GetNode()->GetId() << " application received CH status notification: " << msg);

            if (msg == "BECOME_CH")
            {
                NotifyGDT(clusterNodeApp, true);
                m_isCH = true;
            }
            else if (msg == "STOP_CH")
            {
                NotifyGDT(clusterNodeApp, false);
                m_isCH = false;
            }   

            return;
        }

        // Handles the notification of CH Promotion in the GDT
        // might want to have the gdt store the list of CH here locally as currently the list of CH is stored globally
        if (Ptr<GDTApp> gdtApp = DynamicCast<GDTApp> (app))
        {
            uint32_t clusterId = header->GetClusterId();
            uint32_t nodeId = header->GetNodeId();

            NS_LOG_INFO("At time " << Simulator::Now().GetSeconds()
                << ", GDT received notification from Cluster " << clusterId
                << " Node " << nodeId
                << " that it " << msg << " to CH"); 
        }
     
    }
}