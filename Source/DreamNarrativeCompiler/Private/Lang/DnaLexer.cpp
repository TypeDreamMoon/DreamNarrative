// Copyright DreamMoon. All Rights Reserved.

#include "Lang/DnaLexer.h"

namespace UE::DreamNarrative::Lang
{
	bool IsDnaReservedWord(const FString& Word)
	{
		static const TSet<FString> Reserved = {
			TEXT("file"), TEXT("character"), TEXT("fact"), TEXT("chapter"), TEXT("quest"), TEXT("dialogue"), TEXT("stage"),
			TEXT("test"), TEXT("explore"), TEXT("channel"), TEXT("event"), TEXT("cooldown"), TEXT("resume"),
			TEXT("if"), TEXT("else"), TEXT("once"), TEXT("set"), TEXT("accept"), TEXT("complete"), TEXT("fail"),
			TEXT("play"), TEXT("emit"), TEXT("wait"), TEXT("advance"), TEXT("end"),
			TEXT("title"), TEXT("priority"), TEXT("track"), TEXT("timeout"), TEXT("available"), TEXT("journal"),
			TEXT("objective"), TEXT("optional"), TEXT("show"), TEXT("on"), TEXT("subquest"), TEXT("reward"),
			TEXT("implied"), TEXT("after"),
			TEXT("duration"), TEXT("base"), TEXT("shots"), TEXT("camera"), TEXT("light"), TEXT("mask"), TEXT("vfx"),
			TEXT("ui"), TEXT("anim"), TEXT("game"), TEXT("sequence"), TEXT("restore"),
			TEXT("and"), TEXT("or"), TEXT("not"), TEXT("true"), TEXT("false"), TEXT("visited"), TEXT("random"),
			TEXT("chance"), TEXT("extern"), TEXT("session"), TEXT("server"), TEXT("client"), TEXT("shared"),
			TEXT("range"), TEXT("in"), TEXT("was"), TEXT("for"), TEXT("player"),
			TEXT("archive"), TEXT("entry"), TEXT("profile"), TEXT("progress"),
		};
		return Reserved.Contains(Word);
	}
}
