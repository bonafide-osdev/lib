//device.h
//network device definition
//used by networking drivers

#ifndef _device_h_
#define _device_h_

struct netdevice
{
	char name[24];	//nic name
	char mac[6];	//MAC address
	int base_addr;  //base address
	char dev_addr[32];
};

#endif
