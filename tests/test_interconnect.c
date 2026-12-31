#include "interconnect.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct{unsigned calls;agi_status result;} Endpoint;
static agi_status send_fake(void*ctx,const char*s,const char*t,const void*d,size_t n,
    MessageType type,uint64_t c){
 (void)type;
 Endpoint*e=(Endpoint*)ctx;(void)s;(void)t;(void)d;(void)n;(void)c;++e->calls;return e->result;
}
int main(void){
 const InterconnectPath paths[]={{INTERCONNECT_LINK_UCIE,INTERCONNECT_PROTOCOL_PCIE},{
     INTERCONNECT_LINK_UCIE,INTERCONNECT_PROTOCOL_CXL},{
         INTERCONNECT_LINK_PCIE,INTERCONNECT_PROTOCOL_PCIE},{
             INTERCONNECT_LINK_PCIE,INTERCONNECT_PROTOCOL_CXL},{
                 INTERCONNECT_LINK_ETHERNET,INTERCONNECT_PROTOCOL_ETHERNET}};
 const InterconnectPath bad={INTERCONNECT_LINK_ETHERNET,INTERCONNECT_PROTOCOL_PCIE};
 Endpoint base={0,AGI_OK},modern={0,AGI_ERR_NOT_FOUND},legacy={0,AGI_OK};
 InterconnectCapabilities mc={
     INTERCONNECT_CAP_MESSAGES | INTERCONNECT_CAP_BULK_TRANSFER |
         INTERCONNECT_CAP_REMOTE | INTERCONNECT_CAP_ORDERED,
     3, 6, 1048576, 100000};
 InterconnectCapabilities lc={
     INTERCONNECT_CAP_MESSAGES|INTERCONNECT_CAP_LEGACY|INTERCONNECT_CAP_SOFTWARE,1,2,4096,100};
 InterconnectRequirements req={INTERCONNECT_CAP_MESSAGES,64,1,1,1};
 InterconnectSelection sel;const char data[]="packet";size_t i;
 interconnect_reset();
     assert(interconnect_register_backend(bad,"bad",send_fake,&base)==AGI_ERR_INVALID);
 for(i=0;i<5;i++)assert(interconnect_register_backend(paths[i],"backend",send_fake,&base)==AGI_OK);
 assert(interconnect_send(paths[4],"a","b",data,sizeof(data),1)==AGI_OK);
 assert(base.calls==1);assert(interconnect_unregister_backend(paths[0])==AGI_OK);
 assert(interconnect_register_provider("modern",INTERCONNECT_TRANSPORT_CXL,100,mc,send_fake,
     &modern)==AGI_OK);
 assert(interconnect_register_provider("legacy",INTERCONNECT_TRANSPORT_LEGACY_BUS,10,lc,
     send_fake,&legacy)==AGI_OK);
 assert(interconnect_select_provider(&req,&sel)==AGI_OK&&strcmp(sel.provider_name,"modern")==0);
 assert(interconnect_send_auto(&req,"a","b",data,sizeof(data),MSG_NOTIFY,2,&sel)==AGI_OK);
 assert(strcmp(sel.provider_name,"legacy")==0&&modern.calls==1&&legacy.calls==1);
 req.allow_legacy=0;req.allow_software=0;req.minimum_protocol_revision=4;
 assert(interconnect_select_provider(&req,&sel)==AGI_ERR_NOT_FOUND);
 assert(interconnect_unregister_provider("legacy")==AGI_OK);
 assert(interconnect_unregister_provider("modern")==AGI_OK);
 /* discovery, stats, equal-priority fallback */
 interconnect_reset();
 {Endpoint a={0,AGI_ERR_STATE},b={0,AGI_OK};InterconnectProviderInfo info;
  assert(interconnect_provider_count()==0);
  assert(interconnect_provider_info(0,&info)==AGI_ERR_NOT_FOUND);
  assert(interconnect_register_provider("peer-a",INTERCONNECT_TRANSPORT_PCIE,50,mc,
      send_fake,&a)==AGI_OK);
  assert(interconnect_register_provider("peer-b",INTERCONNECT_TRANSPORT_ETHERNET,50,mc,
      send_fake,&b)==AGI_OK);
  assert(interconnect_provider_count()==2);
  assert(interconnect_find_provider("peer-b",&info)==AGI_OK&&info.priority==50);
  assert(strcmp(interconnect_transport_name(info.transport),"ethernet")==0);
  assert(strcmp(interconnect_transport_name((InterconnectTransport)99),"unknown")==0);
  req.allow_legacy=1;req.allow_software=1;req.minimum_protocol_revision=1;
  assert(interconnect_send_auto(&req,"a","b",data,sizeof(data),MSG_NOTIFY,3,&sel)==AGI_OK);
  assert(strcmp(sel.provider_name,"peer-b")==0&&a.calls==1&&b.calls==1);
  assert(interconnect_find_provider("peer-a",
      &info)==AGI_OK&&info.attempts==1&&info.fallbacks==1&&info.successes==0);
  assert(interconnect_find_provider("peer-b",&info)==AGI_OK&&info.attempts==1&&info.successes==1);
  assert(interconnect_find_provider("ghost",&info)==AGI_ERR_NOT_FOUND);
  assert(interconnect_provider_info(0,NULL)==AGI_ERR_INVALID);}
 interconnect_reset();puts("test_interconnect: OK");return 0;
}
