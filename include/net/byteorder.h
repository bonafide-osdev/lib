#ifndef _HEADER_BYTEORDER_
#define _HEADER_BYTEORDER_

static inline unsigned int htonl( unsigned int num )
{
	return( ((num & 0xff) << 24) + ((num & 0xff00) << 8) + ((num & 0xff0000) >> 8) + ((num & 0xff000000) >> 24) );
}

static inline unsigned short htons( unsigned short num )
{
	return( ((num & 0xff) << 8) + ((num & 0xff00) >> 8) );
}

static inline unsigned int ntohl( unsigned int num )
{
	return( ((num & 0xff) << 24) + ((num & 0xff00) << 8) + ((num & 0xff0000) >> 8) + ((num & 0xff000000) >> 24) );
}

static inline unsigned short ntohs( unsigned short num )
{
	return( ((num & 0xff) << 8) + ((num & 0xff00) >> 8) );
}

#endif // ndef _HEADER_BYTEORDER_
