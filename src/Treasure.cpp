#include "Treasure.h"

#include "Catalog.h"
#include "Settings.h"
#include "State.h"

namespace IOD
{
	namespace
	{
		struct ChestID
		{
			RE::FormID       localID;
			std::string_view plugin;
			int              type;
		};

		// Boss chest base records, checked in Skyrim.esm, Dawnguard.esm and Dragonborn.esm.
		constexpr std::array kChests{
			ChestID{ 0x020671, "Skyrim.esm", 1 },      // TreasDraugrChestBoss (58 placed)
			ChestID{ 0x02AAC2, "Dragonborn.esm", 1 },  // DLC2TreasDraugrChestBoss
			ChestID{ 0x03A2B6, "Dragonborn.esm", 1 },  // DLC2dunKolbjornTreasDraugrChestBoss
			ChestID{ 0x020652, "Skyrim.esm", 2 },      // TreasDwarvenChestBoss
			ChestID{ 0x02AABA, "Dragonborn.esm", 2 },  // DLC2TreasDwarvenChestBoss
			ChestID{ 0x02064F, "Skyrim.esm", 3 },      // TreasBanditChestBoss (77 placed)
			ChestID{ 0x02AABF, "Dragonborn.esm", 3 },  // DLC2TreasBanditChestBoss
			ChestID{ 0x020658, "Skyrim.esm", 4 },      // TreasForswornChestBoss
			ChestID{ 0x02065B, "Skyrim.esm", 5 },      // TreasFalmerChestBoss
			ChestID{ 0x0B1176, "Skyrim.esm", 5 },      // TreasFalmerChestBossDwarven
			ChestID{ 0x019DD6, "Dawnguard.esm", 5 },   // DLC01TreasSnowElfChestBoss
			ChestID{ 0x02065D, "Skyrim.esm", 6 },      // TreasWarlockChestBoss
			ChestID{ 0x02C456, "Dragonborn.esm", 6 },  // DLC2TreasWarlockChestBoss
			ChestID{ 0x020664, "Skyrim.esm", 7 },      // TreasVampireChestBoss
			ChestID{ 0x0040A5, "Dawnguard.esm", 7 },   // DLC01SC_ChestBoss (Soul Cairn)
			ChestID{ 0x020661, "Skyrim.esm", 8 },      // TreasWerewolfChestBoss
			ChestID{ 0x02C45A, "Dragonborn.esm", 8 },  // DLC2TreasWerewolfChestBoss
			ChestID{ 0x02C45F, "Dragonborn.esm", 8 },  // DLC2TreasWerebearChestBoss
			ChestID{ 0x020667, "Skyrim.esm", 9 },      // TreasHagravenChestBoss
			ChestID{ 0x0774BF, "Skyrim.esm", 10 },     // TreasGiantChestBoss
			ChestID{ 0x0774C9, "Skyrim.esm", 11 },     // TreasOrcChestBoss
			ChestID{ 0x08B1E8, "Skyrim.esm", 12 },     // TreasCWImperialChestBossSmall
			ChestID{ 0x08B1E9, "Skyrim.esm", 12 },     // TreasCWSonsChestBossSmall
			ChestID{ 0x08B1F0, "Skyrim.esm", 12 },     // TreasCWImperialChestBossLarge
			ChestID{ 0x08B1F1, "Skyrim.esm", 12 },     // TreasCWSonsChestBossLarge
			ChestID{ 0x025E46, "Dragonborn.esm", 13 }, // DLC2TreasRieklingChestBoss
			ChestID{ 0x02C461, "Dragonborn.esm", 13 }, // DLC2TreasApocryphaChestBoss
		};

		std::string Key(std::string_view a_text)
		{
			std::string out;
			for (char c : a_text) {
				if (std::isalnum(static_cast<unsigned char>(c))) {
					out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
				}
			}
			return out;
		}

		double Weight(Rarity a_rarity)
		{
			return a_rarity == Rarity::kLegendary ? 1.0 : a_rarity == Rarity::kRare ? 3.0 : 6.0;
		}
	}

	std::optional<int> ParseTreasure(std::string_view a_text)
	{
		auto key = Key(a_text);
		if (!key.starts_with("treasure")) {
			return std::nullopt;
		}
		key.erase(0, 8);
		if (key.empty()) {
			return 0;
		}
		for (int i = 0; i < static_cast<int>(kTreasureTypes.size()); ++i) {
			if (Key(kTreasureTypes[static_cast<std::size_t>(i)]) == key) {
				return i;
			}
		}
		return std::nullopt;
	}

	std::string TreasureSource(int a_type)
	{
		return fmt::format("Treasure: {}", kTreasureTypes[static_cast<std::size_t>(std::clamp(a_type, 0, static_cast<int>(kTreasureTypes.size()) - 1))]);
	}

	Treasure* Treasure::GetSingleton()
	{
		static Treasure singleton;
		return std::addressof(singleton);
	}

	void Treasure::Load()
	{
		_chestType.clear();
		auto* data = RE::TESDataHandler::GetSingleton();
		for (const auto& chest : kChests) {
			if (auto* form = data ? data->LookupForm(chest.localID, chest.plugin) : nullptr) {
				_chestType[form->GetFormID()] = chest.type;
			}
		}
		spdlog::info("Treasure: {} kind(s) of boss chest", _chestType.size());
	}

	void Treasure::Install()
	{
		if (auto* events = RE::ScriptEventSourceHolder::GetSingleton()) {
			events->AddEventSink<RE::TESActivateEvent>(this);
		}
	}

	RE::BSEventNotifyControl Treasure::ProcessEvent(const RE::TESActivateEvent* a_event, RE::BSTEventSource<RE::TESActivateEvent>*)
	{
		if (!a_event || !a_event->objectActivated || !a_event->actionRef || !a_event->actionRef->IsPlayerRef()) {
			return RE::BSEventNotifyControl::kContinue;
		}
		auto*       chest = a_event->objectActivated.get();
		const auto* base = chest->GetBaseObject();
		const auto  it = base ? _chestType.find(base->GetFormID()) : _chestType.end();
		if (it == _chestType.end()) {
			return RE::BSEventNotifyControl::kContinue;
		}
		auto& state = State::Get();
		if (!state.openedChests.insert(chest->GetFormID()).second) {
			return RE::BSEventNotifyControl::kContinue;  // each chest rolls once
		}
		const int  type = it->second;
		const auto chance = std::clamp(Settings::Get().treasureChance, 0, 100);
		static std::mt19937 rng{ std::random_device{}() };
		if (std::uniform_int_distribution<int>(1, 100)(rng) > chance) {
			return RE::BSEventNotifyControl::kContinue;
		}

		auto*                         player = RE::PlayerCharacter::GetSingleton();
		std::vector<const OutfitSet*> pool;
		std::vector<double>           weights;
		for (const auto& set : Catalog::GetSingleton().Sets()) {
			const bool here = set.HasTreasure(type) || set.HasTreasure(0);
			if (here && !state.owned.contains(set.id) && !state.treasurePlaced.contains(set.id) && IsMet(set.requirement, player)) {
				pool.push_back(&set);
				weights.push_back(Weight(set.rarity));
			}
		}
		if (pool.empty()) {
			return RE::BSEventNotifyControl::kContinue;
		}
		std::discrete_distribution<std::size_t> pick(weights.begin(), weights.end());
		const auto*                             found = pool[pick(rng)];
		for (auto* piece : found->Items()) {
			chest->AddObjectToContainer(piece, nullptr, 1, nullptr);
		}
		state.treasurePlaced.insert(found->id);
		spdlog::info("Treasure: \"{}\" placed in {:08X} ({})", found->name, chest->GetFormID(), kTreasureTypes[static_cast<std::size_t>(type)]);
		RE::SendHUDMessage::ShowHUDMessage("Something rare lies in this chest.");
		return RE::BSEventNotifyControl::kContinue;
	}
}
