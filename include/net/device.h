//device.h
//network device definition
//used by networking drivers

#ifndef _device_h_
#define _device_h_

struct netdevice
{
     char name[24];	//nic name (eg. ne2k or eth0)
     char mac[6];	//MAC address
};

#endif
