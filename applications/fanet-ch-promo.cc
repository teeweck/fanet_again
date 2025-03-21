#include "fanet-ch-promo.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("CHPromoManager");

    CHPromoManager::CHPromoManager()
        : m_isCH(false), m_gdtIp("0.0.0.0")
    {

    }

    CHPromoManager::~CHPromoManager()
    {

    }

    void CHPromoManager::Setup(Ipv4Address gdtIp)
    {
        m_gdtIp = gdtIp;
    }

    bool CHPromoManager::GetCHStatus()
    {
        return m_isCH;
    }

    void CHPromoManager::NotifyGDT(Ptr<FANETApplication> app, bool isCH)
    {
        if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(clusterNodeApp))
        {
            m_isCH = isCH;

            if (isCH) Simulator::ScheduleNow(&CHPromoManager::SendNotifyGdtMessage, this);
            else NS_LOG_DEBUG("Node " << app->GetNode()->GetId() << " demoted back to CH");
        }
    }

    void CHPromoManager::SendNotifyGdtMessage(Ptr<FANETApplication> app)
    {

    }

    void CHPromoManager::HandleCHPromo(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {

    }
}