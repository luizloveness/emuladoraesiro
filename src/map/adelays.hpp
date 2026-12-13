// Copyright (c) Adelays - Licensed under GNU GPL
// Modernized for rAthena / MBROX-Server

#ifndef ADELAYS_HPP
#define ADELAYS_HPP

#define ADELAYS

#include <common/cbasetypes.hpp>
#include <common/mmo.hpp>

struct Adelays_State {
	unsigned int adelays_showinfo : 1;
	unsigned int adelays_log : 1;
	uint16 adelays_last_skill_id;
	uint16 adelays_previous_skill_id;
	int adelays_hitlock;
	t_tick adelays_hitlock_until;
	t_tick adelays_skill_tick;
	int adelays_hackcount;
	int adelays_allowedReduction;
	int adelays_jauge;
	int adelays_infixed;
	int adelays_chain_count;
	int adelays_accumulated_delay;
	int adelays_missing_delay;
	int adelays_expected_hard_delay;
	int adelays_previous_client_delay;
	int adelays_last_client_delay;
	int adelays_last_server_delay;
	int adelays_last_amotion;
	int adelays_last_hard;
	int adelays_last_acceptable_delay;
	int adelays_last_skill_failed;
	int adelays_hard_ignore;
	char adelays_player_name[NAME_LENGTH];
	char adelays_last_result[32];
};

struct Adelays_Config {
	int adelays_tol;
	int adelays_hitlock_time_tolerance;
	int adelays_incr;
	int adelays_enable;
	int adelays_max_hitlock_count;
	int adelays_hitlock_incr;
	int adelays_reset_time;
	int adelays_reduce_hitlock_on_correct;
	int adelays_reduce_hitlock_on_hitlock;
	int adelays_reduce_hackcount_on_correct;
	int adelays_reduce_hackcount_on_hitlock;
	int adelays_fixeddelay_tol;
	int adelays_buffer_size;
	int adelays_max_infixed;
	int adelays_buffer_time;
	int adelays_scroll_fix;
	int adelays_jauge_kept_multiplicator_on_new_skill_without_delay;
	int adelays_jauge_kept_multiplicator;
	int adelays_fix_delay_multiplicator;
	int adelays_jauge_augmentation_multiplicator;
	int adelays_jauge_to_decrease_multiplicator;
	int adelays_max_hackcount_to_get_jauge;
	int adelays_acceptable_multiplicator_for_jauge;
	int adelays_delay_multiplicator_to_reduce_hackcount;
	int adelays_max_infixed_to_get_jauge;
	int adelays_allow_buffer_on_fixed;
	int adelays_max_aspd;
	int adelays_jauge_added_after_cutanim;
	int adelays_min_jauge_multiplicator;
	int adelays_allow_harddelays;
	int adelays_put_hard_limit_on_all_skills;
	int adelays_hard_chain_limit;
	int adelays_sit_delay_bodyreloc;
};

extern struct Adelays_Config adelays_config;

int adelays_battle_config_read(void);
void adelays_set_defaults(void);
int adelays_init(void);
int adelays_read_db(void);

int adelays_is_enabled(void);
float adelays_getVersion(void);
t_tick adelays_gettick(void);

int adelays_is_sit_allowed(struct Adelays_State *adstate);
int adelays_recordSkillDelay(uint16 skillid, t_tick delayfix, int cooldown, struct Adelays_State *adstate, t_tick tick, unsigned short amotion, short _class, unsigned char sex, unsigned int isRiding, int minskilldelay);
void adelays_set1HitLock(struct Adelays_State *adstate);
void adelays_setHitLock(struct Adelays_State *adstate);
void adelays_setHitLockUntil(struct Adelays_State *adstate, t_tick tick);
void adelays_dataset(struct Adelays_State *adstate, const char *name);
int adelays_canuseitem(t_itemid nameid, t_tick canact_tick);
int adelays_get_log_message(char message[256], struct Adelays_State *adstate);
int adelays_process_record(t_tick tick, t_tick *canact_tick, struct Adelays_State *adstate, int minskilldelay);
void adelays_skillFailed(struct Adelays_State *adstate);
int adelays_set_damages(struct Adelays_State *srcadstate, struct Adelays_State *destadstate, uint16 skillId, t_tick tick, int sdelay, int damage, int div);

int adelays_time_to_hard(struct Adelays_State *adstate, uint16 skillId);
void adelays_calculateMissingDelay(uint16 skillid, struct Adelays_State *adstate, int amotion, int minskilldelay);
int adelays_get_harddelay(uint16 skillId, int amotion, int skillamount, int minskilldelay);
int adelays_calculateAcceptableDelay(uint16 skillId, int amotion);
int adelays_getFixDelay(unsigned short amotion, uint16 skillid, int minskilldelay);
int adelays_skillHasDoubles(uint16 skillId);
int adelays_canHardDelayOnThatSkill(uint16 id);

int adelays_setJobDelay(int count, int option, int classId, int sex, int per);
int adelays_setItemDelays(t_itemid nameid, int option);
int adelays_setskillDelays(const char *skillName, int delayAt150, int delayAt190, int option, int allowhitlock);
int adelays_setSkillHardDelays(const char *skillName, int delayAt150, int delayAt190, int chainMax, int doubles);

int adelays_get_force_harddelay(uint16 id);
int adelays_getHardDelayChainCount(uint16 id);
int adelays_get_harddelay190(uint16 id);
int adelays_get_harddelay150(uint16 id);
int adelays_get_delay190(uint16 id);
int adelays_get_delay150(uint16 id);
int adelays_get_option(uint16 id);
int adelays_get_allowhitlock(uint16 id);

#endif /* ADELAYS_HPP */
