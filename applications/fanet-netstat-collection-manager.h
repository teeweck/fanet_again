#ifndef FANET_GDT_NETSTAT_MANAGER_H
#define FANET_GDT_NETSTAT_MANAGER_H

#include "ns3/core-module.h"
#include "ns3/FANETHeader.h"
#include "ns3/packet.h"
#include "ns3/fanet-application.h"

namespace ns3
{
    class NetstatCollectionManager : public Object
    {
        public:
            static TypeId GetTypeId();
            NetstatCollectionManager();
            virtual ~NetstatCollectionManager();

            void Setup(double timeout, uint32_t maxRetries, double waitTime);

            void StartGatherNetstat(double startTime, double interval);
            void GatherNetstat(double interval);

            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            void SendRequest();
            void ResendRequest(uint32_t nodeId);
            void SendResponse();

        private:
            std::map<uint32_t, RequestEvent> m_timeoutEvent;
            std::vector<uint32_t> m_retryCount;

            double m_timeout;
            uint32_t m_maxRetries;
            double m_waitTime;
            
            void HandleTimeout(uint32_t nodeId);
    };
}

#endif