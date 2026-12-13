// Copyright (c) Adelays - Licensed under GNU GPL
// Modernized for rAthena / MBROX-Server

#include "adelays.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <cmath>
#include <ctime>
#include <unordered_map>
#include <vector>
#include <string>
#include <algorithm>

#include <common/showmsg.hpp>
#include <common/timer.hpp>
#include <common/nullpo.hpp>
#include <common/utils.hpp>
#include <common/strlib.hpp>
#include <common/cbasetypes.hpp>

#include "skill.hpp"
#include "map.hpp"
#include "clif.hpp"
#include "pc.hpp"

struct adelays_jobDelay {
	int classId;
	int option;
	int sex;
	float per;
};

struct _adelays_skill_db {
	int adelays_delay150;
	int adelays_delay190;
	int adelays_harddelay150;
	int adelays_harddelay190;
	int adelays_force_harddelay;
	int adelays_harddelay_chain_max;
	int adelays_harddelay_is_double;
	int adelays_option;
	int adelays_allowhitlock;
};

static std::unordered_map<t_itemid, int> adelays_item_db;
static std::vector<adelays_jobDelay> adelays_jobDelays;
static std::unordered_map<uint16, _adelays_skill_db> adelays_skill_db;

struct Adelays_Config adelays_config;

static const struct _adelays_data {
	const char* str;
	int* val;
	int defval;
	int min;
	int max;
} adelays_data[] = {
	{ "adelays_tol", &adelays_config.adelays_tol, 100, 1, INT_MAX },
	{ "adelays_adelays_hitlock_time_tolerance", &adelays_config.adelays_hitlock_time_tolerance, 200, 0, INT_MAX },
	{ "adelays_hitlock_time_tolerance", &adelays_config.adelays_hitlock_time_tolerance, 200, 0, INT_MAX },
	{ "adelays_fixeddelay_tol", &adelays_config.adelays_fixeddelay_tol, 30, 0, INT_MAX },
	{ "adelays_incr", &adelays_config.adelays_incr, 1, 0, INT_MAX },
	{ "adelays_hitlock_incr", &adelays_config.adelays_hitlock_incr, 1, 0, INT_MAX },
	{ "adelays_max_hitlock_count", &adelays_config.adelays_max_hitlock_count, 3, 0, INT_MAX },
	{ "adelays_reset_time", &adelays_config.adelays_reset_time, 1000000, 0, INT_MAX },
	{ "adelays_reduce_hitlock_on_correct", &adelays_config.adelays_reduce_hitlock_on_correct, 1, 0, INT_MAX },
	{ "adelays_reduce_hitlock_on_hitlock", &adelays_config.adelays_reduce_hitlock_on_hitlock, 1, 0, INT_MAX },
	{ "adelays_enable", &adelays_config.adelays_enable, 1, 0, INT_MAX },
	{ "adelays_reduce_hackcount_on_correct", &adelays_config.adelays_reduce_hackcount_on_correct, 0, 0, INT_MAX },
	{ "adelays_reduce_hackcount_on_hitlock", &adelays_config.adelays_reduce_hackcount_on_hitlock, 1, 0, INT_MAX },
	{ "adelays_buffer_time", &adelays_config.adelays_buffer_time, 50, 0, INT_MAX },
	{ "adelays_buffer_size", &adelays_config.adelays_buffer_size, 2, 0, INT_MAX },
	{ "adelays_max_infixed", &adelays_config.adelays_max_infixed, 20, 0, INT_MAX },
	{ "adelays_scroll_fix", &adelays_config.adelays_scroll_fix, 1, 0, INT_MAX },
	{ "adelays_jauge_kept_multiplicator_on_new_skill_without_delay", &adelays_config.adelays_jauge_kept_multiplicator_on_new_skill_without_delay, 4, 0, INT_MAX },
	{ "adelays_jauge_kept_multiplicator", &adelays_config.adelays_jauge_kept_multiplicator, 3, 0, INT_MAX },
	{ "adelays_fix_delay_multiplicator", &adelays_config.adelays_fix_delay_multiplicator, 5, 0, INT_MAX },
	{ "adelays_jauge_augmentation_multiplicator", &adelays_config.adelays_jauge_augmentation_multiplicator, 3, 0, INT_MAX },
	{ "adelays_jauge_to_decrease_multiplicator", &adelays_config.adelays_jauge_to_decrease_multiplicator, 2, 0, INT_MAX },
	{ "adelays_max_hackcount_to_get_jauge", &adelays_config.adelays_max_hackcount_to_get_jauge, 1, 0, INT_MAX },
	{ "adelays_acceptable_multiplicator_for_jauge", &adelays_config.adelays_acceptable_multiplicator_for_jauge, 2, 0, INT_MAX },
	{ "adelays_delay_multiplicator_to_reduce_hackcount", &adelays_config.adelays_delay_multiplicator_to_reduce_hackcount, 3, 0, INT_MAX },
	{ "adelays_max_infixed_to_get_jauge", &adelays_config.adelays_max_infixed_to_get_jauge, 1, 0, INT_MAX },
	{ "adelays_allow_buffer_on_fixed", &adelays_config.adelays_allow_buffer_on_fixed, 0, 0, INT_MAX },
	{ "adelays_max_aspd", &adelays_config.adelays_max_aspd, 195, 0, INT_MAX },
	{ "adelays_jauge_added_after_cutanim", &adelays_config.adelays_jauge_added_after_cutanim, 20, 0, INT_MAX },
	{ "adelays_min_jauge_multiplicator", &adelays_config.adelays_min_jauge_multiplicator, 4, 0, INT_MAX },
	{ "adelays_allow_harddelays_on_doubles_skills", &adelays_config.adelays_allow_harddelays, 1, 0, INT_MAX },
	{ "adelays_allow_harddelays", &adelays_config.adelays_allow_harddelays, 1, 0, INT_MAX },
	{ "adelays_put_hard_limit_on_all_skills", &adelays_config.adelays_put_hard_limit_on_all_skills, 0, 0, INT_MAX },
	{ "adelays_hard_chain_limit", &adelays_config.adelays_hard_chain_limit, 4, 0, INT_MAX },
	{ "adelays_sit_delay_bodyreloc", &adelays_config.adelays_sit_delay_bodyreloc, 2000, 0, INT_MAX },
};

static int adelays_set_value(const char* w1, const char* w2)
{
	int val = config_switch(w2);

	int i;
	ARR_FIND(0, ARRAYLENGTH(adelays_data), i, strcmpi(w1, adelays_data[i].str) == 0);
	if (i == ARRAYLENGTH(adelays_data))
		return 0; // not found

	if (val < adelays_data[i].min || val > adelays_data[i].max) {
		ShowWarning("Value for setting '%s': %s is invalid (min:%i max:%i)! Defaulting to %i...\n", w1, w2, adelays_data[i].min, adelays_data[i].max, adelays_data[i].defval);
		val = adelays_data[i].defval;
	}

	*adelays_data[i].val = val;
	return 1;
}

void adelays_set_defaults(void)
{
	for (size_t i = 0; i < ARRAYLENGTH(adelays_data); i++)
		*adelays_data[i].val = adelays_data[i].defval;
}

int adelays_battle_config_read(void)
{
	char line[1024], w1[1024], w2[1024];+	FILE* fp = fopen("conf/battle/adelays.conf", "r");
	if (fp == nullptr) {
		ShowError("File not found: conf/battle/adelays.conf\n");
		return 0;
	}

	while (fgets(line, sizeof(line), fp)) {
		if (line[0] == '/' && line[1] == '/')
			continue;
		if (sscanf(line, "%1023[^:]:%1023s", w1, w2) != 2)
			continue;
		if (adelays_set_value(w1, w2) == 0)
			ShowWarning("Unknown setting '%s' in file conf/battle/adelays.conf\n", w1);
	}

	fclose(fp);
	return 1;
}

int adelays_init(void)
{
	adelays_set_defaults();
	adelays_battle_config_read();
	adelays_read_db();
	return 0;
}

float adelays_getVersion(void)
{
	return 4.3f;
}

int adelays_is_enabled(void)
{
	return (adelays_config.adelays_enable == 1);
}

t_tick adelays_gettick(void)
{
	return gettick();
}

static const _adelays_skill_db* adelays_find_skill(uint16 id)
{
	auto it = adelays_skill_db.find(id);
	if (it != adelays_skill_db.end())
		return &it->second;
	return nullptr;
}

int adelays_canHardDelayOnThatSkill(uint16 id)
{
	if (!adelays_config.adelays_allow_harddelays)
		return 0;
	if (!adelays_get_force_harddelay(id))
		return 0;
	return 1;
}

int adelays_get_harddelay150(uint16 id)
{
	const _adelays_skill_db* sk = adelays_find_skill(id);
	return sk ? sk->adelays_harddelay150 : 0;
}

int adelays_get_harddelay190(uint16 id)
{
	const _adelays_skill_db* sk = adelays_find_skill(id);
	return sk ? sk->adelays_harddelay190 : 0;
}

int adelays_get_force_harddelay(uint16 id)
{
	const _adelays_skill_db* sk = adelays_find_skill(id);
	return sk ? sk->adelays_force_harddelay : 0;
}

int adelays_getHardDelayChainCount(uint16 id)
{
	const _adelays_skill_db* sk = adelays_find_skill(id);
	return sk ? sk->adelays_harddelay_chain_max : 1;
}

int adelays_get_delay150(uint16 id)
{
	const _adelays_skill_db* sk = adelays_find_skill(id);
	return sk ? sk->adelays_delay150 : 0;
}

int adelays_get_delay190(uint16 id)
{
	const _adelays_skill_db* sk = adelays_find_skill(id);
	return sk ? sk->adelays_delay190 : 0;
}

int adelays_get_option(uint16 id)
{
	const _adelays_skill_db* sk = adelays_find_skill(id);
	return sk ? sk->adelays_option : 0;
}

int adelays_get_allowhitlock(uint16 id)
{
	const _adelays_skill_db* sk = adelays_find_skill(id);
	return sk ? sk->adelays_allowhitlock : 1;
}

int adelays_skillHasDoubles(uint16 skillId)
{
	const _adelays_skill_db* sk = adelays_find_skill(skillId);
	return sk ? (sk->adelays_harddelay_is_double == 1) : 0;
}

int adelays_setskillDelays(const char *skillName, int delayAt150, int delayAt190, int option, int allowhitlock)
{
	uint16 id = skill_name2id(skillName);
	if (!id)
		return 0;

	_adelays_skill_db &entry = adelays_skill_db[id];
	entry.adelays_delay150 = delayAt150;
	entry.adelays_delay190 = delayAt190;
	entry.adelays_harddelay150 = delayAt150;
	entry.adelays_harddelay190 = delayAt190;
	entry.adelays_force_harddelay = 0;
	entry.adelays_harddelay_chain_max = 1;
	entry.adelays_harddelay_is_double = 0;
	entry.adelays_option = option;
	entry.adelays_allowhitlock = allowhitlock;
	return 1;
}

int adelays_setSkillHardDelays(const char *skillName, int delayAt150, int delayAt190, int chainMax, int doubles)
{
	uint16 id = skill_name2id(skillName);
	if (!id)
		return 0;

	_adelays_skill_db &entry = adelays_skill_db[id];
	entry.adelays_harddelay150 = delayAt150;
	entry.adelays_harddelay190 = delayAt190;
	entry.adelays_harddelay_chain_max = chainMax;
	entry.adelays_force_harddelay = 1;
	entry.adelays_harddelay_is_double = doubles;
	return 1;
}

int adelays_setItemDelays(t_itemid nameid, int option)
{
	adelays_item_db[nameid] = option;
	return 1;
}

int adelays_setJobDelay(int count, int option, int classId, int sex, int per)
{
	adelays_jobDelay jd;
	jd.classId = classId;
	jd.option = option;
	jd.sex = sex;
	jd.per = (float)(per / 100.0f);
	adelays_jobDelays.push_back(jd);
	return 1;
}

int adelays_read_db(void)
{
	ShowStatus("<Adelays> : Loading database...\n");
	ShowStatus("<Adelays> : State of Adelays : %d\n", adelays_config.adelays_enable);

	char line[1024], skillName[200];
	int delayAt150, delayAt190, option, doubles, count = 0, classId, per, sex, itemoption, allowhitlock, chainMax;
	t_itemid nameid;

	adelays_skill_db.clear();
	adelays_jobDelays.clear();
	adelays_item_db.clear();

	// 1. Read skills.
	FILE* file = fopen("db/adelay/adelays_skill_delays.txt", "r");
	if (file == nullptr) {
		ShowError("<Adelays> : File not found: db/adelay/adelays_skill_delays.txt\n");
	} else {
		count = 0;
		while (fgets(line, sizeof(line), file)) {
			if (line[0] == '/' && line[1] == '/')
				continue;
			if (sscanf(line, "%199[^,],%d,%d,%d,%d", skillName, &delayAt150, &delayAt190, &option, &allowhitlock) < 5)
				continue;
			if (adelays_setskillDelays(skillName, delayAt150, delayAt190, option, allowhitlock) == 0) {
				ShowInfo("<Adelays> : Unknown skill in adelays_skill_delays.txt (%s).\n", skillName);
			} else {
				if (adelays_config.adelays_put_hard_limit_on_all_skills == 1) {
					adelays_setSkillHardDelays(skillName, delayAt150 * adelays_config.adelays_hard_chain_limit, delayAt190 * adelays_config.adelays_hard_chain_limit, adelays_config.adelays_hard_chain_limit, 0);
				}
				count++;
			}
		}
		fclose(file);
		ShowStatus("<Adelays> : Adelays Skill Delays Configuration Ready For %d Skills.\n", count);
	}

	// 2. Read skills hard delays.
	file = fopen("db/adelay/adelays_hard_delays.txt", "r");
	if (file == nullptr) {
		ShowError("<Adelays> : File not found: db/adelay/adelays_hard_delays.txt\n");
	} else {
		count = 0;
		while (fgets(line, sizeof(line), file)) {
			if (line[0] == '/' && line[1] == '/')
				continue;
			if (sscanf(line, "%199[^,],%d,%d,%d,%d", skillName, &delayAt150, &delayAt190, &chainMax, &doubles) < 5)
				continue;
			if (adelays_setSkillHardDelays(skillName, delayAt150, delayAt190, chainMax, doubles) == 0) {
				ShowInfo("<Adelays> : Unknown skill in adelays_hard_delays.txt (%s).\n", skillName);
			} else {
				count++;
			}
		}
		fclose(file);
		ShowStatus("<Adelays> : Adelays Hard Skill Delays Configuration Ready For %d Skills.\n", count);
	}

	// 3. Read items delays.
	file = fopen("db/adelay/adelays_item_delays.txt", "r");
	if (file == nullptr) {
		ShowError("<Adelays> : File not found: db/adelay/adelays_item_delays.txt\n");
	} else {
		count = 0;
		while (fgets(line, sizeof(line), file)) {
			if (line[0] == '/' && line[1] == '/')
				continue;
			unsigned int raw_nameid = 0;
			if (sscanf(line, "%u,%d", &raw_nameid, &itemoption) < 2)
				continue;
			nameid = (t_itemid)raw_nameid;
			adelays_setItemDelays(nameid, itemoption);
			count++;
		}
		fclose(file);
		ShowStatus("<Adelays> : Adelays Items Delays Configuration Ready For %d Items.\n", count);
	}

	// 4. Read job delays.
	file = fopen("db/adelay/adelays_job_delays.txt", "r");
	if (file == nullptr) {
		ShowError("<Adelays> : File not found: db/adelay/adelays_job_delays.txt\n");
	} else {
		count = 0;
		while (fgets(line, sizeof(line), file)) {
			if (line[0] == '/' && line[1] == '/')
				continue;
			if (sscanf(line, "%d,%d,%d,%d", &option, &classId, &sex, &per) < 4)
				continue;
			adelays_setJobDelay(count, option, classId, sex, per);
			count++;
		}
		fclose(file);
		ShowStatus("<Adelays> : Adelays Jobs Adjustments Configuration Read For %d Jobs.\n", count);
	}

	return 0;
}

int adelays_canuseitem(t_itemid nameid, t_tick canact_tick)
{
	if (adelays_config.adelays_scroll_fix < 1)
		return 1;

	auto it = adelays_item_db.find(nameid);
	if (it != adelays_item_db.end() && it->second == 1) {
		if (DIFF_TICK(adelays_gettick(), canact_tick) < 0) {
			return 0;
		}
	}
	return 1;
}

void adelays_dataset(struct Adelays_State *adstate, const char *name)
{
	nullpo_retv(adstate);
	adstate->adelays_skill_tick = adelays_gettick();
	adstate->adelays_last_skill_id = 0;
	adstate->adelays_previous_skill_id = 0;
	adstate->adelays_hackcount = 0;
	adstate->adelays_hitlock = 0;
	adstate->adelays_hitlock_until = adelays_gettick();
	adstate->adelays_infixed = 0;
	adstate->adelays_showinfo = 0;
	adstate->adelays_jauge = 0;
	adstate->adelays_allowedReduction = 0;
	adstate->adelays_expected_hard_delay = 0;
	adstate->adelays_missing_delay = 0;
	adstate->adelays_previous_client_delay = 0;
	adstate->adelays_last_client_delay = 0;
	adstate->adelays_last_server_delay = 0;
	adstate->adelays_last_amotion = 0;
	adstate->adelays_last_hard = 0;
	adstate->adelays_last_acceptable_delay = 0;
	adstate->adelays_last_skill_failed = 0;
	adstate->adelays_hard_ignore = 0;
	safestrncpy(adstate->adelays_player_name, name ? name : "", sizeof(adstate->adelays_player_name));
	safestrncpy(adstate->adelays_last_result, "NONE", sizeof(adstate->adelays_last_result));
}

void adelays_set1HitLock(struct Adelays_State *adstate)
{
	nullpo_retv(adstate);
	adstate->adelays_hitlock = std::max(1, adstate->adelays_hitlock);
}

void adelays_skillFailed(struct Adelays_State *adstate)
{
	nullpo_retv(adstate);
	adstate->adelays_last_skill_failed = 1;
}

void adelays_setHitLock(struct Adelays_State *adstate)
{
	nullpo_retv(adstate);
	adstate->adelays_hitlock += adelays_config.adelays_hitlock_incr;
	adstate->adelays_hitlock = std::min(adelays_config.adelays_max_hitlock_count, adstate->adelays_hitlock);
}

void adelays_setHitLockUntil(struct Adelays_State *adstate, t_tick tick)
{
	nullpo_retv(adstate);
	adstate->adelays_hitlock_until = tick + adelays_config.adelays_hitlock_time_tolerance;
}

int adelays_calculateAcceptableDelay(uint16 skillId, int amotion)
{
	const int max_aspd = 190;
	const int min_aspd = 150;

	int at150 = adelays_get_delay150(skillId);
	int at190 = adelays_get_delay190(skillId);

	float a = (float)(at190 - at150) / (float)(max_aspd - min_aspd);
	float b = -((a * max_aspd) - at190);

	int acceptableAnimationDelay = (int)((a * amotion) + b);
	acceptableAnimationDelay += adelays_config.adelays_tol;

	return acceptableAnimationDelay;
}

int adelays_get_harddelay(uint16 skillId, int amotion, int skillamount, int minskilldelay)
{
	int maxSkillAmount = adelays_getHardDelayChainCount(skillId);
	if (maxSkillAmount <= 0)
		maxSkillAmount = 1;
	if (skillamount <= 0)
		skillamount = maxSkillAmount;

	float rapport = (float)skillamount / (float)maxSkillAmount;

	const int max_aspd = 190;
	const int min_aspd = 150;

	int at150 = adelays_get_harddelay150(skillId);
	int at190 = adelays_get_harddelay190(skillId);

	float a = (float)(at190 - at150) / (float)(max_aspd - min_aspd);
	float b = -((a * max_aspd) - at190);

	int harddelay = (int)((a * amotion) + b);

	if (adelays_skillHasDoubles(skillId)) {
		return (int)(harddelay * rapport);
	} else {
		return (int)((harddelay * rapport) + minskilldelay * skillamount);
	}
}

void adelays_calculateMissingDelay(uint16 skillid, struct Adelays_State *adstate, int amotion, int minskilldelay)
{
	nullpo_retv(adstate);
	if (adstate->adelays_chain_count == 0) {
		adstate->adelays_missing_delay = 0;
		return;
	}

	if (!adelays_canHardDelayOnThatSkill(skillid)) {
		adstate->adelays_missing_delay = 0;
		return;
	}

	adstate->adelays_missing_delay = adelays_get_harddelay(skillid, amotion, adstate->adelays_chain_count, minskilldelay) - adstate->adelays_accumulated_delay;

	if (adstate->adelays_missing_delay < 0) {
		adstate->adelays_missing_delay = 0;
	}
}

static void adelays_setExpectedFirstChainHardDelay(uint16 skillid, struct Adelays_State *adstate, int amotion, int minskilldelay)
{
	int chainDoubles = adelays_getHardDelayChainCount(skillid) - 1;
	adstate->adelays_expected_hard_delay = adelays_get_harddelay(skillid, amotion, 0, minskilldelay) - ((minskilldelay + 50) * chainDoubles);
}

static int adelays_apply_class_adjustement(uint16 skillId, int acceptableAnimationDelay, short _class, unsigned char sex, unsigned int isRiding)
{
	int option = adelays_get_option(skillId);

	for (const auto& jd : adelays_jobDelays) {
		if (jd.classId == _class && jd.sex == sex && jd.option == option) {
			acceptableAnimationDelay = (int)(acceptableAnimationDelay * jd.per);
			break;
		}
	}

	switch (_class) {
	case JOB_PALADIN:
	case JOB_PALADIN2:
		if (!isRiding && (option == 2)) {
			acceptableAnimationDelay = (int)(acceptableAnimationDelay * 0.66f);
		}
		break;

	case JOB_KNIGHT:
	case JOB_KNIGHT2:
	case JOB_LORD_KNIGHT:
	case JOB_LORD_KNIGHT2:
		if (isRiding && (option == 2)) {
			acceptableAnimationDelay = (int)(acceptableAnimationDelay * 0.70f);
		}
		break;
	}

	return acceptableAnimationDelay;
}

int adelays_is_sit_allowed(struct Adelays_State *adstate)
{
	nullpo_ret(adstate);
	if (adstate->adelays_last_skill_id == MO_BODYRELOCATION) {
		if (DIFF_TICK(adelays_gettick(), adstate->adelays_skill_tick) < adelays_config.adelays_sit_delay_bodyreloc) {
			return 0;
		}
	}
	return 1;
}

int adelays_getFixDelay(unsigned short amotion, uint16 skillid, int minskilldelay)
{
	int acceptableAnimationDelay;
	const int max_aspd = 190;
	const int min_aspd = 150;

	int option = adelays_get_option(skillid);
	if (option > 0) {
		int at150 = adelays_get_delay150(skillid);
		int at190 = adelays_get_delay190(skillid);

		float a = (float)(at190 - at150) / (float)(max_aspd - min_aspd);
		float b = -((a * max_aspd) - at190);

		acceptableAnimationDelay = (int)((a * amotion) + b);
		acceptableAnimationDelay += adelays_config.adelays_tol;
	} else {
		acceptableAnimationDelay = minskilldelay;
	}

	return acceptableAnimationDelay + std::min(150, acceptableAnimationDelay / 5);
}

int adelays_time_to_hard(struct Adelays_State *adstate, uint16 skillId)
{
	nullpo_ret(adstate);
	return (adstate->adelays_chain_count >= adelays_getHardDelayChainCount(skillId));
}

int adelays_process_record(t_tick tick, t_tick *canact_tick, struct Adelays_State *adstate, int minskilldelay)
{
	nullpo_ret(adstate);
	nullpo_ret(canact_tick);

	int response = 0;
	uint16 skillId = adstate->adelays_last_skill_id;
	int clientdelay = adstate->adelays_last_client_delay;

	// Check fixed delays
	if (adstate->adelays_infixed > 0) {
		adstate->adelays_infixed -= 1;
		if (adstate->adelays_infixed > 0) {
			(*canact_tick) = i64max((*canact_tick), tick + adelays_getFixDelay(adstate->adelays_last_amotion, adstate->adelays_previous_skill_id, minskilldelay));
		}
	} else {
		if ((adstate->adelays_hackcount > 0) && (adstate->adelays_jauge == 0)) {
			adstate->adelays_infixed = std::min(adelays_config.adelays_max_infixed, adstate->adelays_hackcount);
			(*canact_tick) = i64max((*canact_tick), tick + adelays_getFixDelay(adstate->adelays_last_amotion, adstate->adelays_previous_skill_id, minskilldelay));
		}
	}

	// Check hard delays
	adstate->adelays_last_hard = 0;

	if (!adstate->adelays_hard_ignore) {
		if (adelays_canHardDelayOnThatSkill(skillId)) {
			int fullHardDelay = adelays_get_harddelay(skillId, adstate->adelays_last_amotion, 0, minskilldelay);
			int missingDelay = 0;

			if ((skillId != adstate->adelays_previous_skill_id) || (clientdelay > fullHardDelay)) {
				adstate->adelays_chain_count = 1;
				if (adelays_skillHasDoubles(skillId)) {
					adstate->adelays_accumulated_delay = adelays_get_harddelay(skillId, adstate->adelays_last_amotion, 3, minskilldelay);
				} else {
					adstate->adelays_accumulated_delay = adelays_get_harddelay(skillId, adstate->adelays_last_amotion, 1, minskilldelay);
				}
				adstate->adelays_previous_client_delay = adstate->adelays_accumulated_delay;
			} else {
				if (adstate->adelays_expected_hard_delay > 0) {
					if (adelays_skillHasDoubles(skillId) && clientdelay < adstate->adelays_expected_hard_delay * 0.50f) {
						adstate->adelays_chain_count--;
						safestrncpy(adstate->adelays_last_result, "CANCELLED", sizeof(adstate->adelays_last_result));
						missingDelay = (adstate->adelays_expected_hard_delay - clientdelay) + (int)((adstate->adelays_expected_hard_delay - (clientdelay * 2)) * 0.2f);
						(*canact_tick) = i64max((*canact_tick) + missingDelay, tick + missingDelay);
						adstate->adelays_last_hard = missingDelay;
						response = 2;
					} else if (clientdelay < adstate->adelays_expected_hard_delay) {
						adstate->adelays_chain_count--;
						safestrncpy(adstate->adelays_last_result, "CANCELLED", sizeof(adstate->adelays_last_result));
						missingDelay = (adstate->adelays_expected_hard_delay - clientdelay) + (int)((adstate->adelays_expected_hard_delay - clientdelay) * 0.2f);
						(*canact_tick) = i64max((*canact_tick) + missingDelay, tick + missingDelay);
						adstate->adelays_last_hard = missingDelay;
						response = 2;
					}
				}

				adstate->adelays_chain_count++;
				adstate->adelays_accumulated_delay += clientdelay;
				adstate->adelays_previous_client_delay = clientdelay;
			}

			adelays_calculateMissingDelay(skillId, adstate, adstate->adelays_last_amotion, minskilldelay);
			adstate->adelays_expected_hard_delay = 0;

			if (adelays_time_to_hard(adstate, skillId)) {
				missingDelay = adstate->adelays_missing_delay + (int)(adstate->adelays_missing_delay * 0.33f);
				adstate->adelays_last_hard = missingDelay;
				(*canact_tick) = i64max((*canact_tick) + missingDelay, tick + missingDelay);
				adstate->adelays_chain_count = 0;
				adstate->adelays_accumulated_delay = 0;

				if (adelays_skillHasDoubles(skillId)) {
					adelays_setExpectedFirstChainHardDelay(skillId, adstate, adstate->adelays_last_amotion, minskilldelay);
				}
			}
		}
	}

	// File Log System
	if (adstate->adelays_log == 1) {
		time_t rawtime;
		time(&rawtime);
		char timestr[64];
		struct tm* timeinfo = localtime(&rawtime);
		if (timeinfo)
			strftime(timestr, sizeof(timestr), "%Y-%m-%d %H:%M:%S", timeinfo);
		else
			safestrncpy(timestr, "Unknown", sizeof(timestr));

		FILE *fp = fopen("conf/adelays_log.txt", "a+");
		if (fp) {
			fprintf(fp, "[%s] %s : SD:%04d CD:%04d HTC:%d HKC:%02d BUF:%02d ASPD:%d HD:%04dms HDC:%d [%s] %s\n",
				timestr,
				adstate->adelays_player_name,
				adstate->adelays_last_server_delay,
				adstate->adelays_last_client_delay,
				adstate->adelays_hitlock,
				adstate->adelays_hackcount,
				adstate->adelays_jauge,
				adstate->adelays_last_amotion,
				adstate->adelays_last_hard,
				adstate->adelays_chain_count,
				skill_get_name(adstate->adelays_last_skill_id),
				adstate->adelays_last_result);
			fclose(fp);
		}

		ShowInfo("AD:%04d SD:%04d CD:%04d HTC:%d HKC:%02d BUF:%02d ASP:%d HD:%04dms HDC:%d [%s] %s\n",
			adstate->adelays_last_acceptable_delay,
			adstate->adelays_last_server_delay,
			adstate->adelays_last_client_delay,
			adstate->adelays_hitlock,
			adstate->adelays_hackcount,
			adstate->adelays_jauge,
			adstate->adelays_last_amotion,
			adstate->adelays_last_hard,
			adstate->adelays_chain_count,
			skill_get_name(adstate->adelays_last_skill_id),
			adstate->adelays_last_result);
	}

	return response;
}

int adelays_get_log_message(char message[256], struct Adelays_State *adstate)
{
	nullpo_ret(adstate);
	snprintf(message, 256, "SD:%04d CD:%04d HT:%d HK:%02d BUF:%02d ASPD:%03d HD:%04dms HDC:%d [%s] %s",
		adstate->adelays_last_server_delay,
		adstate->adelays_last_client_delay,
		adstate->adelays_hitlock,
		adstate->adelays_hackcount,
		adstate->adelays_jauge,
		adstate->adelays_last_amotion,
		adstate->adelays_last_hard,
		adstate->adelays_chain_count,
		skill_get_name(adstate->adelays_last_skill_id),
		adstate->adelays_last_result);
	return 0;
}

int adelays_recordSkillDelay(uint16 skillid, t_tick delayfix, int cooldown, struct Adelays_State *adstate, t_tick tick, unsigned short oriamotion, short _class, unsigned char sex, unsigned int isRiding, int minskilldelay)
{
	nullpo_ret(adstate);

	if (adelays_config.adelays_enable != 1)
		return 1;

	if (adstate->adelays_last_skill_id == 0)
		adstate->adelays_last_skill_id = skillid;

	uint16 oldskillId = adstate->adelays_last_skill_id;
	int serverTotaldelay = (int)std::max((t_tick)cooldown, delayfix);
	t_tick clientTotalDelay = DIFF_TICK(tick, adstate->adelays_skill_tick);

	if (clientTotalDelay < 0 || serverTotaldelay < 0)
		return 1;

	int amotion = cap_value((2000 - oriamotion) / 10, 150, adelays_config.adelays_max_aspd);
	adstate->adelays_last_amotion = amotion;

	if (clientTotalDelay >= adelays_config.adelays_reset_time) {
		adstate->adelays_hackcount = 0;
		adstate->adelays_infixed = 0;
		adstate->adelays_hitlock = 0;
		adstate->adelays_jauge = 0;
	}

	if (clientTotalDelay >= 5000) {
		if (adstate->adelays_hitlock > 1)
			adstate->adelays_hitlock = 1;
	}

	safestrncpy(adstate->adelays_last_result, "CORRECT", sizeof(adstate->adelays_last_result));
	if (adstate->adelays_infixed > 0) {
		safestrncpy(adstate->adelays_last_result, "FIXED", sizeof(adstate->adelays_last_result));
	}

	int oldskilloption = adelays_get_option(oldskillId);
	int option = adelays_get_option(skillid);
	int allowhitlock = adelays_get_allowhitlock(skillid);
	int acceptableAnimationDelay = 0;

	if ((option > 0) && (oldskilloption > 0)) {
		acceptableAnimationDelay = adelays_calculateAcceptableDelay(oldskillId, amotion);
		int nextAcceptableAnimationDelay = adelays_calculateAcceptableDelay(skillid, amotion);

		if (oldskillId != skillid) {
			if (adstate->adelays_jauge > (nextAcceptableAnimationDelay * adelays_config.adelays_buffer_size))
				adstate->adelays_jauge = nextAcceptableAnimationDelay * adelays_config.adelays_buffer_size;
		}
	} else {
		if (oldskillId != skillid && adelays_config.adelays_jauge_kept_multiplicator_on_new_skill_without_delay > 0) {
			adstate->adelays_jauge = adstate->adelays_jauge / adelays_config.adelays_jauge_kept_multiplicator_on_new_skill_without_delay;
		}
		acceptableAnimationDelay = 0;

		if ((oldskilloption == 0) && option > 0) {
			safestrncpy(adstate->adelays_last_result, "CUTANIM", sizeof(adstate->adelays_last_result));
			if (adstate->adelays_last_skill_id != skillid) {
				adstate->adelays_jauge = adelays_config.adelays_jauge_added_after_cutanim;
			}
		} else {
			safestrncpy(adstate->adelays_last_result, "NODELAY", sizeof(adstate->adelays_last_result));
		}
	}

	acceptableAnimationDelay = adelays_apply_class_adjustement(skillid, acceptableAnimationDelay, _class, sex, isRiding);
	adstate->adelays_last_acceptable_delay = acceptableAnimationDelay;
	adstate->adelays_last_client_delay = (int)clientTotalDelay;
	adstate->adelays_last_server_delay = serverTotaldelay;

	adstate->adelays_previous_skill_id = oldskillId;
	adstate->adelays_last_skill_id = skillid;
	adstate->adelays_skill_tick = tick;
	adstate->adelays_hard_ignore = 0;

	int diff = acceptableAnimationDelay - (int)clientTotalDelay;

	if ((option > 0) && (oldskilloption > 0) && (serverTotaldelay < acceptableAnimationDelay) && (clientTotalDelay < acceptableAnimationDelay)) {
		if (adstate->adelays_last_skill_failed > 0) {
			safestrncpy(adstate->adelays_last_result, "FAIL", sizeof(adstate->adelays_last_result));
			adstate->adelays_hard_ignore = 1;
		} else if ((adstate->adelays_jauge > 0) && (adstate->adelays_jauge >= (diff / std::max(1, adelays_config.adelays_jauge_augmentation_multiplicator)))) {
			if (diff < 10) {
				diff *= 4;
			} else if (diff < acceptableAnimationDelay / 10) {
				diff *= 6;
			} else if (diff < acceptableAnimationDelay / 8) {
				diff *= 3;
			} else if (diff < acceptableAnimationDelay / 6) {
				diff *= 2;
			} else if (diff < acceptableAnimationDelay / 4) {
				// No change
			} else {
				diff = (int)(diff * 0.5f);
			}

			adstate->adelays_jauge = std::max(0, adstate->adelays_jauge - (diff / std::max(1, adelays_config.adelays_jauge_to_decrease_multiplicator)));
			safestrncpy(adstate->adelays_last_result, "BUFFER", sizeof(adstate->adelays_last_result));

			if ((adstate->adelays_hitlock > 0) && allowhitlock) {
				safestrncpy(adstate->adelays_last_result, "HITLK/DCING", sizeof(adstate->adelays_last_result));
			}
		} else {
			adstate->adelays_jauge = 0;

			if (((adstate->adelays_hitlock > 0) || (DIFF_TICK(tick, adstate->adelays_hitlock_until) < 0)) && allowhitlock) {
				if ((adstate->adelays_hitlock >= 2) && (adstate->adelays_hackcount >= 1)) {
					adstate->adelays_hackcount -= 1;
				}

				if (adstate->adelays_hitlock > 0) {
					adstate->adelays_hitlock -= adelays_config.adelays_reduce_hitlock_on_hitlock;
					adstate->adelays_hitlock = std::max(0, adstate->adelays_hitlock);
				}

				adstate->adelays_hard_ignore = 1;
				safestrncpy(adstate->adelays_last_result, "HITLK/DCING", sizeof(adstate->adelays_last_result));

				if (DIFF_TICK(tick, adstate->adelays_hitlock_until) < 0) {
					safestrncpy(adstate->adelays_last_result, "CHAIN", sizeof(adstate->adelays_last_result));
				}
			} else {
				safestrncpy(adstate->adelays_last_result, "HACK", sizeof(adstate->adelays_last_result));
				adstate->adelays_hackcount += adelays_config.adelays_incr;
				adstate->adelays_hackcount = std::min(adstate->adelays_hackcount, adelays_config.adelays_max_infixed);
			}

			if ((!allowhitlock) && (adstate->adelays_hitlock > 0)) {
				adstate->adelays_hitlock -= adelays_config.adelays_reduce_hitlock_on_hitlock;
				adstate->adelays_hitlock = std::max(0, adstate->adelays_hitlock);
			}
		}
	} else {
		if ((option > 0) && (oldskilloption > 0)) {
			if (adstate->adelays_infixed < 1) {
				if (clientTotalDelay < (acceptableAnimationDelay * 3)) {
					adstate->adelays_hackcount -= (int)ceil((double)clientTotalDelay / std::max(10, std::max(serverTotaldelay, acceptableAnimationDelay)));
				} else {
					adstate->adelays_hackcount -= 1;
				}
				adstate->adelays_hackcount -= adelays_config.adelays_reduce_hackcount_on_correct;
			}

			if ((adstate->adelays_hackcount <= adelays_config.adelays_max_hackcount_to_get_jauge) && (adstate->adelays_infixed < adelays_config.adelays_max_infixed_to_get_jauge)) {
				if (clientTotalDelay < ((acceptableAnimationDelay * adelays_config.adelays_acceptable_multiplicator_for_jauge) + adelays_config.adelays_buffer_time)) {
					int t = (int)clientTotalDelay - acceptableAnimationDelay;
					if (t > 0 && adelays_config.adelays_min_jauge_multiplicator > 0) {
						if (t < (acceptableAnimationDelay / 10))
							adstate->adelays_jauge += std::max(acceptableAnimationDelay / adelays_config.adelays_min_jauge_multiplicator, t);
						else if (t < (acceptableAnimationDelay / 5))
							adstate->adelays_jauge += std::max(acceptableAnimationDelay / adelays_config.adelays_min_jauge_multiplicator, (int)(t * 1.5f));
						else if (t < (acceptableAnimationDelay / 2))
							adstate->adelays_jauge += std::max(acceptableAnimationDelay / adelays_config.adelays_min_jauge_multiplicator, (int)(t * 1.8f));
						else
							adstate->adelays_jauge += std::max(acceptableAnimationDelay / adelays_config.adelays_min_jauge_multiplicator, t * 2);
					}
				} else if (clientTotalDelay > ((acceptableAnimationDelay * adelays_config.adelays_acceptable_multiplicator_for_jauge) + adelays_config.adelays_buffer_time)) {
					if (adelays_config.adelays_jauge_kept_multiplicator > 0)
						adstate->adelays_jauge = acceptableAnimationDelay / adelays_config.adelays_jauge_kept_multiplicator;
				}
			} else if ((adstate->adelays_infixed >= adelays_config.adelays_max_infixed_to_get_jauge) && adelays_config.adelays_allow_buffer_on_fixed) {
				int t = std::max(0, (int)clientTotalDelay - adelays_getFixDelay(amotion, oldskillId, minskilldelay));
				adstate->adelays_jauge += t;
			}

			if (adstate->adelays_jauge > (acceptableAnimationDelay * adelays_config.adelays_buffer_size))
				adstate->adelays_jauge = acceptableAnimationDelay * adelays_config.adelays_buffer_size;
		} else {
			if (adstate->adelays_allowedReduction == 1 && (adstate->adelays_infixed < 1)) {
				adstate->adelays_hackcount -= adelays_config.adelays_reduce_hackcount_on_hitlock;
				adstate->adelays_allowedReduction = 0;
			}
		}

		adstate->adelays_hackcount = std::max(0, adstate->adelays_hackcount);
		if (adstate->adelays_hitlock > 0)
			adstate->adelays_hitlock -= 1;
		adstate->adelays_hitlock = std::max(0, adstate->adelays_hitlock);
	}

	if (option > 0)
		adstate->adelays_allowedReduction = 1;

	adstate->adelays_last_skill_failed = 0;
	return 0;
}

int adelays_set_damages(struct Adelays_State *srcadstate, struct Adelays_State *destadstate, uint16 skillId, t_tick tick, int sdelay, int damage, int div)
{
	if (damage > 0) {
		if (srcadstate) {
			switch (skillId) {
			case AL_HEAL:
				adelays_set1HitLock(srcadstate);
				break;
			default:
				break;
			}
		}

		if (destadstate) {
			adelays_setHitLock(destadstate);
			if (div > 1)
				adelays_setHitLockUntil(destadstate, tick + sdelay + div * 200);
		}
	}

	return 0;
}
