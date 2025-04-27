#ifndef FANET_CONGESTION_H
#define FANET_CONGESTION_H

#include "ns3/node.h"
#include "ns3/tdma-wifi-mac.h"
#include "ns3/FANETHeader.h"
#include "ns3/fanet-packet-processor.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/fanet-network-statistic-info.h"

namespace ns3
{

    enum CongestionRequestType {
        CONGESTION_STATUS,
        NETWORK_CONGESTION_STATUS,
        REQUEST_COMPLETED,
        REQUEST_FAILED
    };

    typedef struct _CongestionRequestStatus {
        CongestionRequestType reqType;
        EventId eventId;
    } CongestionRequestStatus;


    class FANETApplication;
    class CongestionManager : public Object
    {
        public: 
            static TypeId GetTypeId();
            CongestionManager();
            virtual ~CongestionManager();
            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, Ptr<TdmaWifiMac> mac, size_t congestionThreshold, double timeout, uint32_t maxRetries);

            void StartTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);

            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, CongestionRequestType reqType);
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, CongestionRequestType reqType);
            bool isCongested(Ptr<FANETPacketProcessor> packetProcessor);
        
        private:
            Ptr<TdmaWifiMac> m_mac;
            bool m_isCongested;
            uint32_t m_congestionTreshold;

            std::vector<uint32_t> m_retryCount;
            std::vector<CongestionRequestStatus> m_timeoutEvent;

            double m_timeout;
            uint32_t m_maxRetries;
            Ptr<FANETTopologyHelper> m_fanet;

            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);
    }; 
}

#endif