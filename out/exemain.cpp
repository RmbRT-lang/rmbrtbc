int main(int argc, char**argv)
{
	__rl::BoundedRangePtr<char> args[argc];
	for(int i = 0; i < argc; i++)
	{
		unsigned s = 0;
		while(argv[i][s]) ++s;
		args[i] = __rl::slice_for(argv[i], s);
	}

	return __rlc_main(__rl::slice_for(args, argc));
}