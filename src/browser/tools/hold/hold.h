#pragma once

#include "browser/core/core.h"

namespace browser {

	struct hold_rule {

		const wchar_t* weapon;
		const wchar_t* menu;
		const wchar_t* family;

	};

	constexpr hold_rule hold_rules [ ] = {

		{ L"awp", L"rifle_awp_idle", L"rifle" },
		{ L"ssg08", L"rifle_ssg08_idle", L"rifle" },
		{ L"scar20", L"rifle_scar_idle", L"rifle" },
		{ L"g3sg1", L"rifle02_idle_g3sg", L"rifle" },
		{ L"galil", L"rifle02_idle_awp_galil", L"rifle" },
		{ L"famas", L"famas_idle", L"rifle" },
		{ L"m249", L"m249_idle", L"rifle" },
		{ L"negev", L"negev_idle", L"rifle" },
		{ L"nova", L"nova_idle", L"rifle" },
		{ L"xm1014", L"xm1014_idle", L"rifle" },
		{ L"mag7", L"mag7_idle", L"rifle" },
		{ L"sawedoff", L"shotgun_idle", L"rifle" },
		{ L"ump45", L"ump45_idle", L"rifle" },
		{ L"p90", L"p90_idle", L"rifle" },
		{ L"bizon", L"bizon_idle", L"rifle" },
		{ L"mp7", L"mp7_idle", L"rifle" },
		{ L"mp9", L"mp7_idle", L"rifle" },
		{ L"mp5sd", L"mp7_idle", L"rifle" },
		{ L"mac10", L"mp7_idle", L"rifle" },
		{ L"m4a1", L"rifle_idle_handrepo_m4", L"rifle" },
		{ L"aug", L"rifle_idle_handrepo_aug", L"rifle" },
		{ L"sg556", L"rifle_idle_handrepo_aug", L"rifle" },
		{ L"elite", L"elite_idle", L"pistol" },
		{ L"deagle", L"revolver_idle", L"pistol" },
		{ L"revolver", L"revolver_idle", L"pistol" },
		{ L"glock", L"pistol_idle", L"pistol" },
		{ L"hkp2000", L"pistol_idle", L"pistol" },
		{ L"usp", L"pistol_idle", L"pistol" },
		{ L"p250", L"pistol_idle", L"pistol" },
		{ L"fiveseven", L"pistol_idle", L"pistol" },
		{ L"tec9", L"pistol_idle", L"pistol" },
		{ L"cz75", L"pistol_idle", L"pistol" },
		{ L"taser", L"pistol_idle", L"pistol" },
		{ L"knife_push", L"pushknife_idle", L"knife" },
		{ L"knife", L"knife_idle", L"knife" },
		{ L"bayonet", L"knife_idle", L"knife" },
		{ L"c4", L"c4_idle", L"c4" },
		{ L"molotov", L"molotov_idle", L"grenade" },
		{ L"incendiary", L"molotov_idle", L"grenade" },
		{ L"grenade", L"frag_idle", L"grenade" },
		{ L"flashbang", L"frag_idle", L"grenade" },
		{ L"decoy", L"frag_idle", L"grenade" },
		{ L"", L"rifle02_idle", L"rifle" },

	};

	constexpr int32_t hold_bare_rule = 34;

	constexpr double hold_travel_span = 256.0;

	constexpr float hold_travel_least = 10.0f;

	constexpr const wchar_t* hold_upper_from = L"spine_0";

	constexpr int32_t hold_move_count = 10;

	constexpr const wchar_t* hold_move_names [ hold_move_count ] = { L"Menu", L"Idle", L"Walk", L"Run", L"Crouch", L"Crouch walk", L"Jump", L"Draw", L"Reload", L"Shoot" };

	constexpr const wchar_t* hold_move_stems [ hold_move_count ] = { L"", L"idle_", L"walk_n_", L"run_n_", L"idle_crouch_", L"crouch_n_", L"jump_stand_", L"draw_", L"reload_", L"shoot_" };

	constexpr int32_t hold_match_limit = 8;

	const hold_rule& hold_rule_for ( const wchar_t* weapon_path );

	void hold_pose_matrix ( const formats::nm_pose& pose, float* out );

	void hold_multiply ( const float* a, const float* b, float* out );

	void hold_bone_position ( const formats::nm_skeleton& skeleton, const staple::list < formats::nm_pose >& pose, int32_t bone, float* out );

	void hold_measure_travel ( const formats::nm_skeleton& skeleton, const formats::nm_part& body, float* velocity );

}