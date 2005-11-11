// (ideas for capabilities: nothing uses this yet)
typedef u32 cap;
typedef u64 access_mask;
typedef u64 kaccess_mask;
static const cap invalid_cap = 0xFFFFFFFF;

// Info about the cap, passed from IPC.
struct cap_info {
	cap cap_id;
	cap owner;
	cap user;
	access_mask access;
	kaccess_mask kaccess;
	u32 server_id;
};

cap cap_myself(void); // capability for the current thread
cap cap_process(void); // capability for the current process
cap copy_cap(cap in, id,blah); // make a copy of a capability - 
                               // redirecting the original won't affect this
cap child_cap(cap in, id, blah); // make a copy of a capability -
                                 // redirecting the original will affect this

// All these need the right permissions to use. For example, auth will
// probably not let anyone set their user capability...
bool set_owner(cap in, cap owner); // set the owner (which the kernel will send interesting events to)
bool set_user(cap in, cap user); // set the user
bool set_id(cap in, u32 id); // set the server's ID (not sure how this will work with redirects)
bool cap_redirect(cap in, cap to); // change a redirect to point somewhere else
bool cap_delete(cap in); // destroy a capability
struct cap_info get_info(cap in); // get a cap_info struct for a capability

// Predefined kernel caps
cap destroy_on_close(void); // Set this as a thread's owner to destroy
                            // it when its refcount reaches zero.
