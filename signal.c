__sig_handler __sig_handlers[32];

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
