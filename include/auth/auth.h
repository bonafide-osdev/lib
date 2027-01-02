#ifndef _AUTH_H
#define _AUTH_H

#include "sys/types.h"
#include "sys/cap.h"

#define AUTH_AUTH_USER 0xAA0
#define AUTH_ADD_SERV 0xAA5
#define AUTH_ADD_PROGRAM 0xAA6
#define AUTH_GET_SERVICE 0xA65
#define AUTH_SERVICE_CAP 0xA5C
#define AUTH_BECOME_USER 0xAB0
#define AUTH_GET_MOUNT 0xAB5
#define AUTH_OFFER_SERVICE 0xAA7
#define AUTH_USER_NAME 0xAA9
#define AUTH_LOCK_TIME 0xAB7

typedef struct user_s {
	u64 uid;
} user_t;

// What auth is sent
typedef struct auth_s {
	u32 type;
	u32 data_length;
	char data[];
} auth_packet;

// (AUTH_ADD_SERV) a program: the data is its name (with no 0 at the end), and the
// cap to talk to it with is sent with the message. auth sends it on to the program,
// which can talk to auth from then on

// (AUTH_ADD_PROGRAM) a program that a user has started: it's theirs, and isn't a service.
// auth sends it an AUTH_ADD_SERV (with no name). Only loader can send this
typedef struct auth_add_program_s {
	u32 user;
} auth_add_program;

// (AUTH_GET_SERVICE) the data is the name of a program, and auth's answer has a new
// cap to talk to it with (none: there isn't one)

// (AUTH_SERVICE_CAP) auth tells a program that someone has a new cap to talk to it
// with (from AUTH_GET_SERVICE)
typedef struct auth_service_cap_s {
	cap_id cap; // the program's end of it
	u32 user; // who they were when they asked for it (0: nobody's logged in)
	u32 rights; // and what they're allowed to do: AUTH_RIGHT_*
} auth_service_cap;

#define AUTH_RIGHT_NETWORK 1 // say what the network cards' addresses are
#define AUTH_RIGHT_DRIVERS 2 // restart drivers

// (AUTH_OFFER_SERVICE) a user's program is a service, only for that user's other programs. The data is
// its name. There can't be one with that name already (the system's, or theirs), and it's only until
// the program ends. auth's answer is one of these. Then it's sent an AUTH_SERVICE_CAP for each client
typedef struct auth_offered_s {
	auth_packet header;
	u32 ok;
} auth_offered;

// (AUTH_AUTH_USER) is this really that user ? auth sends it back, with the answer.
// (AUTH_BECOME_USER) the same, and if it is, the program that asked is that user's
// from then on
typedef struct user_auth_s {
	char name[32]; // (these are ended by a 0)
	char secret[64];
	u32 uid; // auth says who this is (they start from 1)
	bool success;
	u32 wait; // if it isn't, how many seconds is it until auth looks at another for this name ? (After a few wrong ones it says no until then)
} user_auth_t;

// (AUTH_USER_NAME) what's a user called ? Or if uid is 0, who's called this ? auth sends it back with both of them (uid is 0:
// there's nobody)
typedef struct auth_user_name_s {
	u32 uid;
	char name[32]; // (it's ended by a 0)
} auth_user_name_t;

// (AUTH_GET_MOUNT) one of a user's mount points: what they can use, and what they call it. auth
// sends it back, with the rest of it. (Only for VFS)
typedef struct auth_get_mount_s {
	u32 user;
	u32 index; // (from 0)
	u32 permissions; // AUTH_MOUNT_* (0: there are no more)
	char name[16]; // (these are ended by a 0) "*": all of the file systems, by their own names
	char disk[16]; // or what the file system's own name is
	char path[128]; // and the directory on it that they get
} auth_get_mount_t;

// (AUTH_LOCK_TIME) how long can a screen that a user's looking at be left alone before it's locked ? A user's program can only ask
// about its own user, and change it (that's forgotten when the computer stops). auth sends it back with how it is now
typedef struct auth_lock_time_s {
	u32 user; // (0: whose program it is. In the answer: there isn't one)
	u32 seconds; // (0: it's never locked)
	u32 set; // is that to be changed ?
} auth_lock_time_t;

#define AUTH_LOCK_LEAST 5 // (seconds) any less than this and it couldn't be used

#define AUTH_MOUNT_READ 1
#define AUTH_MOUNT_WRITE 2

// These are in libauth, for programs that loader tells auth about.
// Wait for auth to say hello. This has to be first
bool auth_init_connect(void);
// Or for loader, which auth hears from first: this is the cap for it
void auth_use(cap_id cap);
// The cap that auth's messages come from
cap_id auth_get_cap(void);
bool auth_user_compare(user_t u1, user_t u2); // are they the same user?
// A new cap to talk to a program with ("devmgr", ...). It's 0 if there isn't one.
// (Another thread that's waiting for any message could get the answer to this)
cap_id auth_get_service(const char *name);
// Be a service with this name, for programs of the same user. false: there's one already, or it can't be
// (nobody's logged in to this program)
bool auth_offer_service(const char *name);
// This program is that user's from now on: services are told so when it gets caps for
// them. false: that isn't their password
bool auth_become_user(const char *name, const char *pass);
// Is this really that user ? Returns who they are (0: that isn't their password). This program stays whose it is
u32 auth_check_user(const char *name, const char *pass);
// And if it isn't, how many seconds is it until that can be asked again ? (Until then it's always no)
u32 auth_try_user(const char *name, const char *pass, u32 *wait);
// Which user has this name ? (0: nobody)
u32 auth_find_user(const char *name);
// And what's this one called ? false: there isn't one
bool auth_get_user_name(u32 user, char name[32]);
// How long until a screen that they've left is locked ? (*seconds is 0: never.) false: auth didn't say
bool auth_get_lock_time(u32 user, u32 *seconds);
// Change it for this program's user, until the computer stops
bool auth_set_lock_time(u32 seconds);
// Keep that in their home, and use what's there (for programs that a user has started, once they can use files)
bool auth_save_lock_time(u32 seconds);
void auth_restore_lock_time(void);
// Get one of a user's mount points. false: there isn't one with this index
bool auth_get_mount(u32 user, u32 index, auth_get_mount_t *mount);
// auth can say that someone has a cap for us (AUTH_SERVICE_CAP) while any of those wait
// for its answer. This gets the next of them. false: there are no more
bool auth_kept_client(auth_service_cap *client);

#endif	/*	_AUTH_H	*/
