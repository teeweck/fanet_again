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

            void Setup(double timeout, uint32_t maxRetries);

            void GatherNetstat(double startTime);

            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            void SendRequest();
            void SendResponse();

        private:
            std::map<uint32_t, RequestEvent> m_timeoutEvent;

            double m_timeout;
            uint32_t m_maxRetries;
            
            void HandleTimeout(uint32_t nodeId);
            bool IsRequestInProgress(uint32_t nodeId);
            
    };
}

#endif