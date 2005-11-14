// (ideas for capabilities: nothing uses this yet)
typedef u32 cap;
typedef u64 feature_mask;
static const cap invalid_cap = 0xFFFFFFFF;

// Info about the cap, passed from IPC.
struct cap_info {
	cap cap_id; // the owners cap id
	pid_t owner; // what process sent this to us
	feature_mask features; // feature flags (to identify different types of caps)
	u32 id; // my uid that i assigned it
};

bool cap_reg_providor(char *name, bool check_auth); // register myself as a providor (for the service name), caps need checking by auth (if check_auth true)

cap cap_get_cap(char *name); // get a cap from providor (called name)

bool destroy_cap(cap capid); // destroy a cap
char *cap_user_name(cap_info cap); // get the username of the cap holder

/* NEW IPC FUNC's

send_ipc(cap capid, ipc_mesg *out, ipc_mesg *in);
reply_ipc(cap_info cap, ipc_mesg *out);
recv_ipc(cap_info *cap, ipc_mesg *in);

*/
