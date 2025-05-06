#include "fanet-netstat-collection-manager.h"

namespace ns3
{
    TypeId NetstatCollectionManager::GetTypeId()
    {
        static TypeId tid = 
            TypeId("NetstatCollectionManager")
            .SetParent<ns3::Object>()
            .AddConstructor<NetstatCollectionManager>()
            .AddAttribute(  "timeout",
                            "Amount of time to wait after a request is made, before resending the request",
                            DoubleValue(7.0),
                            MakeDoubleAccessor(&NetstatCollectionManager::m_timeout),
                            MakeDoubleChecker<double>())
            .AddAttribute(  "maxRetries",
                            "Max number of times to resend a request, before giving up",
                            UintegerValue(3),
                            MakeUintegerAccessor(&NetstatCollectionManager::m_maxRetries),
                            MakeUintegerChecker<uint32_t>());

        return tid;
    }

    NetstatCollectionManager::NetstatCollectionManager()
    {

    }

    NetstatCollectionManager::~NetstatCollectionManager()
    {

    }

    void NetstatCollectionManager::Setup(double timeout, uint32_t maxRetries)
    {
        m_timeout = timeout;
        m_maxRetries = maxRetries;
    }

    void NetstatCollectionManager::GatherNetstat(double startTime)
    {

    }

    void NetstatCollectionManager::HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {

    }

    void NetstatCollectionManager::HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from)
    {

    }

    void NetstatCollectionManager::SendRequest()
    {

    }

    void NetstatCollectionManager::SendResponse()
    {

    }

    void NetstatCollectionManager::HandleTimeout(uint32_t nodeId)
    {

    }

    bool NetstatCollectionManager::IsRequestInProgress(uint32_t nodeId)
    {
        
    }


}