#pragma once
#include <cstdint>
#include <cstddef>
typedef int esp_err_t; 
#define ESP_OK 0
#define ESP_IPADDR_TYPE_V4 0
struct esp_ip4_addr_t{uint32_t addr;}; struct esp_ip_addr_t{union{esp_ip4_addr_t ip4;}u_addr;uint8_t type;};
struct mdns_ip_addr_t{esp_ip_addr_t addr;mdns_ip_addr_t*next;}; struct mdns_txt_item_t{const char*key;const char*value;};
struct mdns_result_t{mdns_result_t*next;char*hostname;mdns_txt_item_t*txt;size_t txt_count;mdns_ip_addr_t*addr;};
extern "C"{int mdns_init();void mdns_free();int mdns_hostname_set(const char*);int mdns_instance_name_set(const char*);int mdns_delegate_hostname_add(const char*,const mdns_ip_addr_t*);int mdns_delegate_hostname_remove(const char*);
int mdns_service_add(const char*,const char*,const char*,uint16_t,mdns_txt_item_t*,size_t);int mdns_service_remove(const char*,const char*);int mdns_query_a(const char*,uint32_t,esp_ip4_addr_t*);int mdns_query_ptr(const char*,const char*,uint32_t,size_t,mdns_result_t**);void mdns_query_results_free(mdns_result_t*);}
