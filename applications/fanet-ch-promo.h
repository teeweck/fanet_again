#ifndef FANET_CH_PROMO_H
#define FANET_CH_PROMO_H

#include "ns3/FANETHeader.h"
#include "ns3/packet.h"
#include "ns3/address.h"
#include "ns3/fanet-application.h"

namespace ns3
{
    class CHPromoManager
    {
        private:
            bool m_isCH;

        public:

            CHPromoManager();
        
            virtual ~CHPromoManager();

            bool GetCHStatus();

            void NotifyGDT(Ptr<FANETApplication> app, bool isCH);

            void SendNotifGdtMessage(Ptr<FANETApplication> app);

            void HandleCHPromo(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
    };
}

#endif