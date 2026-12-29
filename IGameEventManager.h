namespace ValveSDK
{
	class IGameEventManager
	{
	public:
		bool AddListener(IGameEventListener2 *listener, const char *name, bool bServerSide)
		{
			typedef bool(__thiscall* OriginalFn)(PVOID, IGameEventListener2*, const char*, bool);
			return getvfunc<OriginalFn>(this, 3)(this, listener, name, bServerSide);
		}

		bool FireEvent(ValveSDK::IGameEvent *event, bool bDontBroadcast = false)
		{
			typedef bool(__thiscall* OriginalFn)(PVOID, ValveSDK::IGameEvent*, bool);
			return getvfunc<OriginalFn>(this, 9)(this, event, bDontBroadcast);
		}
	};

}