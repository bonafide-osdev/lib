__sig_handler __sig_handlers[32];
bool __sig_inhandler = false;
unsigned int __sig_recvsignals = 0;

void __sig_dodefault(int err)
{
}

void __sig_err(int err)
{
}

void __sig_ignore(int err)
{
	return;
}

void __sig_handler(int err)
{
	if (sig > 32 || __sig_inhandler)	// got a bad signal or already executing a handler
	{
		return;
	}
	__sig_inhandler = true;
	__sig_recvsignals++;
	__sig_handlers[err]();
	__sig_inhandler = false;
}

__sig_handler signal(int sig, __sig_handler func)
{
	__sig_handler old;
	if (sig > 32)
	{
		return SIG_ERR;
	}
	old = __sig_handlers[sig - 1];
	if (func)
	{
		__sig_handlers[sig - 1] = func;
	}
	return old;
}

int raise(int sig)
{
	return sig;
}
