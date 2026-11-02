#pragma once

namespace IOD
{
	// Kinds of boss chest a set can be found in. The game uses a different boss chest per kind of
	// dungeon (draugr, Dwemer, bandit...), and mod-added dungeons usually reuse them.
	inline constexpr std::array kTreasureTypes{ "Any boss chest", "Nordic ruins", "Dwemer ruins", "Bandit hideouts", "Forsworn camps",
		"Falmer and Snow Elf ruins", "Mage lairs", "Vampire lairs and Soul Cairn", "Werebeast lairs", "Hagraven nests", "Giant camps",
		"Orc strongholds", "Military forts", "Solstheim and Apocrypha" };

	std::optional<int> ParseTreasure(std::string_view a_text);  // "Treasure: Nordic ruins" -> 1
	std::string        TreasureSource(int a_type);              // 1 -> "Treasure: Nordic ruins"

	// The first time the player opens a boss chest, it may hold a full set of the matching kind.
	class Treasure : public RE::BSTEventSink<RE::TESActivateEvent>
	{
	public:
		static Treasure* GetSingleton();
		void             Load();     // resolves the boss chest records (game data loaded)
		void             Install();  // activation sink

		RE::BSEventNotifyControl ProcessEvent(const RE::TESActivateEvent* a_event, RE::BSTEventSource<RE::TESActivateEvent>*) override;

	private:
		std::unordered_map<RE::FormID, int> _chestType;  // boss chest base -> treasure type
	};
}
