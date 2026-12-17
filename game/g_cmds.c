/*
Copyright (C) 1997-2001 Id Software, Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

*/
#include "g_local.h"
#include "m_player.h"

//Ryan add for paralyze/disable
static void P_ProjectSource(gclient_t* client, vec3_t point, vec3_t distance, vec3_t forward, vec3_t right, vec3_t result)//was static
{
	vec3_t	_distance;

	VectorCopy(distance, _distance);
	if (client->pers.hand == LEFT_HANDED)
		_distance[1] *= -1;
	else if (client->pers.hand == CENTER_HANDED)
		_distance[1] = 0;
	G_ProjectSource(point, _distance, forward, right, result);
}

char *ClientTeam (edict_t *ent)
{
	char		*p;
	static char	value[512];

	value[0] = 0;

	if (!ent->client)
		return value;

	strcpy(value, Info_ValueForKey (ent->client->pers.userinfo, "skin"));
	p = strchr(value, '/');
	if (!p)
		return value;

	if ((int)(dmflags->value) & DF_MODELTEAMS)
	{
		*p = 0;
		return value;
	}

	// if ((int)(dmflags->value) & DF_SKINTEAMS)
	return ++p;
}

qboolean OnSameTeam (edict_t *ent1, edict_t *ent2)
{
	char	ent1Team [512];
	char	ent2Team [512];

	if (!((int)(dmflags->value) & (DF_MODELTEAMS | DF_SKINTEAMS)))
		return false;

	strcpy (ent1Team, ClientTeam (ent1));
	strcpy (ent2Team, ClientTeam (ent2));

	if (strcmp(ent1Team, ent2Team) == 0)
		return true;
	return false;
}


void SelectNextItem (edict_t *ent, int itflags)
{
	gclient_t	*cl;
	int			i, index;
	gitem_t		*it;

	cl = ent->client;

	if (cl->chase_target) {
		ChaseNext(ent);
		return;
	}

	// scan  for the next valid one
	for (i=1 ; i<=MAX_ITEMS ; i++)
	{
		index = (cl->pers.selected_item + i)%MAX_ITEMS;
		if (!cl->pers.inventory[index])
			continue;
		it = &itemlist[index];
		if (!it->use)
			continue;
		if (!(it->flags & itflags))
			continue;

		cl->pers.selected_item = index;
		return;
	}

	cl->pers.selected_item = -1;
}

void SelectPrevItem (edict_t *ent, int itflags)
{
	gclient_t	*cl;
	int			i, index;
	gitem_t		*it;

	cl = ent->client;

	if (cl->chase_target) {
		ChasePrev(ent);
		return;
	}

	// scan  for the next valid one
	for (i=1 ; i<=MAX_ITEMS ; i++)
	{
		index = (cl->pers.selected_item + MAX_ITEMS - i)%MAX_ITEMS;
		if (!cl->pers.inventory[index])
			continue;
		it = &itemlist[index];
		if (!it->use)
			continue;
		if (!(it->flags & itflags))
			continue;

		cl->pers.selected_item = index;
		return;
	}

	cl->pers.selected_item = -1;
}

void ValidateSelectedItem (edict_t *ent)
{
	gclient_t	*cl;

	cl = ent->client;

	if (cl->pers.inventory[cl->pers.selected_item])
		return;		// valid

	SelectNextItem (ent, -1);
}


//=================================================================================

/*
==================
Cmd_Give_f

Give items to a client
==================
*/
void Cmd_Give_f (edict_t *ent)
{
	char		*name;
	gitem_t		*it;
	int			index;
	int			i;
	qboolean	give_all;
	edict_t		*it_ent;

	if (deathmatch->value && !sv_cheats->value)
	{
		gi.cprintf (ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
		return;
	}

	name = gi.args();

	if (Q_stricmp(name, "all") == 0)
		give_all = true;
	else
		give_all = false;

	if (give_all || Q_stricmp(gi.argv(1), "health") == 0)
	{
		if (gi.argc() == 3)
			ent->health = atoi(gi.argv(2));
		else
			ent->health = ent->max_health;
		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "weapons") == 0)
	{
		for (i=0 ; i<game.num_items ; i++)
		{
			it = itemlist + i;
			if (!it->pickup)
				continue;
			if (!(it->flags & IT_WEAPON))
				continue;
			ent->client->pers.inventory[i] += 1;
		}
		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "ammo") == 0)
	{
		for (i=0 ; i<game.num_items ; i++)
		{
			it = itemlist + i;
			if (!it->pickup)
				continue;
			if (!(it->flags & IT_AMMO))
				continue;
			Add_Ammo (ent, it, 1000);
		}
		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "armor") == 0)
	{
		gitem_armor_t	*info;

		it = FindItem("Jacket Armor");
		ent->client->pers.inventory[ITEM_INDEX(it)] = 0;

		it = FindItem("Combat Armor");
		ent->client->pers.inventory[ITEM_INDEX(it)] = 0;

		it = FindItem("Body Armor");
		info = (gitem_armor_t *)it->info;
		ent->client->pers.inventory[ITEM_INDEX(it)] = info->max_count;

		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "Power Shield") == 0)
	{
		it = FindItem("Power Shield");
		it_ent = G_Spawn();
		it_ent->classname = it->classname;
		SpawnItem (it_ent, it);
		Touch_Item (it_ent, ent, NULL, NULL);
		if (it_ent->inuse)
			G_FreeEdict(it_ent);

		if (!give_all)
			return;
	}

	if (give_all)
	{
		for (i=0 ; i<game.num_items ; i++)
		{
			it = itemlist + i;
			if (!it->pickup)
				continue;
			if (it->flags & (IT_ARMOR|IT_WEAPON|IT_AMMO))
				continue;
			ent->client->pers.inventory[i] = 1;
		}
		return;
	}

	it = FindItem (name);
	if (!it)
	{
		name = gi.argv(1);
		it = FindItem (name);
		if (!it)
		{
			gi.cprintf (ent, PRINT_HIGH, "unknown item\n");
			return;
		}
	}

	if (!it->pickup)
	{
		gi.cprintf (ent, PRINT_HIGH, "non-pickup item\n");
		return;
	}

	index = ITEM_INDEX(it);

	if (it->flags & IT_AMMO)
	{
		if (gi.argc() == 3)
			ent->client->pers.inventory[index] = atoi(gi.argv(2));
		else
			ent->client->pers.inventory[index] += it->quantity;
	}
	else
	{
		it_ent = G_Spawn();
		it_ent->classname = it->classname;
		SpawnItem (it_ent, it);
		Touch_Item (it_ent, ent, NULL, NULL);
		if (it_ent->inuse)
			G_FreeEdict(it_ent);
	}
}


/*
==================
Cmd_God_f

Sets client to godmode

argv(0) god
==================
*/
void Cmd_God_f (edict_t *ent)
{
	char	*msg;

	if (deathmatch->value && !sv_cheats->value)
	{
		gi.cprintf (ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
		return;
	}

	ent->flags ^= FL_GODMODE;
	if (!(ent->flags & FL_GODMODE) )
		msg = "godmode OFF\n";
	else
		msg = "godmode ON\n";

	gi.cprintf (ent, PRINT_HIGH, msg);
}


/*
==================
Cmd_Notarget_f

Sets client to notarget

argv(0) notarget
==================
*/
void Cmd_Notarget_f (edict_t *ent)
{
	char	*msg;

	if (deathmatch->value && !sv_cheats->value)
	{
		gi.cprintf (ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
		return;
	}

	ent->flags ^= FL_NOTARGET;
	if (!(ent->flags & FL_NOTARGET) )
		msg = "notarget OFF\n";
	else
		msg = "notarget ON\n";

	gi.cprintf (ent, PRINT_HIGH, msg);
}


/*
==================
Cmd_Noclip_f

argv(0) noclip
==================
*/
void Cmd_Noclip_f (edict_t *ent)
{
	char	*msg;

	if (deathmatch->value && !sv_cheats->value)
	{
		gi.cprintf (ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
		return;
	}

	if (ent->movetype == MOVETYPE_NOCLIP)
	{
		ent->movetype = MOVETYPE_WALK;
		msg = "noclip OFF\n";
	}
	else
	{
		ent->movetype = MOVETYPE_NOCLIP;
		msg = "noclip ON\n";
	}

	gi.cprintf (ent, PRINT_HIGH, msg);
}


/*
==================
Cmd_Use_f

Use an inventory item
==================
*/
void Cmd_Use_f (edict_t *ent)
{
	int			index;
	gitem_t		*it;
	char		*s;

	s = gi.args();
	it = FindItem (s);
	if (!it)
	{
		gi.cprintf (ent, PRINT_HIGH, "unknown item: %s\n", s);
		return;
	}
	if (!it->use)
	{
		gi.cprintf (ent, PRINT_HIGH, "Item is not usable.\n");
		return;
	}
	index = ITEM_INDEX(it);
	if (!ent->client->pers.inventory[index])
	{
		gi.cprintf (ent, PRINT_HIGH, "Out of item: %s\n", s);
		return;
	}

	it->use (ent, it);
}


/*
==================
Cmd_Drop_f

Drop an inventory item
==================
*/
void Cmd_Drop_f (edict_t *ent)
{
	int			index;
	gitem_t		*it;
	char		*s;

	s = gi.args();
	it = FindItem (s);
	if (!it)
	{
		gi.cprintf (ent, PRINT_HIGH, "unknown item: %s\n", s);
		return;
	}
	if (!it->drop)
	{
		gi.cprintf (ent, PRINT_HIGH, "Item is not dropable.\n");
		return;
	}
	index = ITEM_INDEX(it);
	if (!ent->client->pers.inventory[index])
	{
		gi.cprintf (ent, PRINT_HIGH, "Out of item: %s\n", s);
		return;
	}

	it->drop (ent, it);
}


/*
=================
Cmd_Inven_f
=================
*/
void Cmd_Inven_f (edict_t *ent)
{
	int			i;
	gclient_t	*cl;

	cl = ent->client;

	cl->showscores = false;
	cl->showhelp = false;

	if (cl->showinventory)
	{
		cl->showinventory = false;
		return;
	}

	cl->showinventory = true;

	gi.WriteByte (svc_inventory);
	for (i=0 ; i<MAX_ITEMS ; i++)
	{
		gi.WriteShort (cl->pers.inventory[i]);
	}
	gi.unicast (ent, true);
}

/*
=================
Cmd_InvUse_f
=================
*/
void Cmd_InvUse_f (edict_t *ent)
{
	gitem_t		*it;

	ValidateSelectedItem (ent);

	if (ent->client->pers.selected_item == -1)
	{
		gi.cprintf (ent, PRINT_HIGH, "No item to use.\n");
		return;
	}

	it = &itemlist[ent->client->pers.selected_item];
	if (!it->use)
	{
		gi.cprintf (ent, PRINT_HIGH, "Item is not usable.\n");
		return;
	}
	it->use (ent, it);
}

/*
=================
Cmd_WeapPrev_f
=================
*/
void Cmd_WeapPrev_f (edict_t *ent)
{
	gclient_t	*cl;
	int			i, index;
	gitem_t		*it;
	int			selected_weapon;

	cl = ent->client;

	if (!cl->pers.weapon)
		return;

	selected_weapon = ITEM_INDEX(cl->pers.weapon);

	// scan  for the next valid one
	for (i=1 ; i<=MAX_ITEMS ; i++)
	{
		index = (selected_weapon + i)%MAX_ITEMS;
		if (!cl->pers.inventory[index])
			continue;
		it = &itemlist[index];
		if (!it->use)
			continue;
		if (! (it->flags & IT_WEAPON) )
			continue;
		it->use (ent, it);
		if (cl->pers.weapon == it)
			return;	// successful
	}
}

/*
=================
Cmd_WeapNext_f
=================
*/
void Cmd_WeapNext_f (edict_t *ent)
{
	gclient_t	*cl;
	int			i, index;
	gitem_t		*it;
	int			selected_weapon;

	cl = ent->client;

	if (!cl->pers.weapon)
		return;

	selected_weapon = ITEM_INDEX(cl->pers.weapon);

	// scan  for the next valid one
	for (i=1 ; i<=MAX_ITEMS ; i++)
	{
		index = (selected_weapon + MAX_ITEMS - i)%MAX_ITEMS;
		if (!cl->pers.inventory[index])
			continue;
		it = &itemlist[index];
		if (!it->use)
			continue;
		if (! (it->flags & IT_WEAPON) )
			continue;
		it->use (ent, it);
		if (cl->pers.weapon == it)
			return;	// successful
	}
}

/*
=================
Cmd_WeapLast_f
=================
*/
void Cmd_WeapLast_f (edict_t *ent)
{
	gclient_t	*cl;
	int			index;
	gitem_t		*it;

	cl = ent->client;

	if (!cl->pers.weapon || !cl->pers.lastweapon)
		return;

	index = ITEM_INDEX(cl->pers.lastweapon);
	if (!cl->pers.inventory[index])
		return;
	it = &itemlist[index];
	if (!it->use)
		return;
	if (! (it->flags & IT_WEAPON) )
		return;
	it->use (ent, it);
}

/*
=================
Cmd_InvDrop_f
=================
*/
void Cmd_InvDrop_f (edict_t *ent)
{
	gitem_t		*it;

	ValidateSelectedItem (ent);

	if (ent->client->pers.selected_item == -1)
	{
		gi.cprintf (ent, PRINT_HIGH, "No item to drop.\n");
		return;
	}

	it = &itemlist[ent->client->pers.selected_item];
	if (!it->drop)
	{
		gi.cprintf (ent, PRINT_HIGH, "Item is not dropable.\n");
		return;
	}
	it->drop (ent, it);
}

/*
=================
Cmd_Kill_f
=================
*/
void Cmd_Kill_f (edict_t *ent)
{
	if((level.time - ent->client->respawn_time) < 5)
		return;
	ent->flags &= ~FL_GODMODE;
	ent->health = 0;
	meansOfDeath = MOD_SUICIDE;
	player_die (ent, ent, ent, 100000, vec3_origin);
}

/*
=================
Cmd_PutAway_f
=================
*/
void Cmd_PutAway_f (edict_t *ent)
{
	ent->client->showscores = false;
	ent->client->showhelp = false;
	ent->client->showinventory = false;
}


int PlayerSort (void const *a, void const *b)
{
	int		anum, bnum;

	anum = *(int *)a;
	bnum = *(int *)b;

	anum = game.clients[anum].ps.stats[STAT_FRAGS];
	bnum = game.clients[bnum].ps.stats[STAT_FRAGS];

	if (anum < bnum)
		return -1;
	if (anum > bnum)
		return 1;
	return 0;
}

/*
=================
Cmd_Players_f
=================
*/
void Cmd_Players_f (edict_t *ent)
{
	int		i;
	int		count;
	char	small[64];
	char	large[1280];
	int		index[256];

	count = 0;
	for (i = 0 ; i < maxclients->value ; i++)
		if (game.clients[i].pers.connected)
		{
			index[count] = i;
			count++;
		}

	// sort by frags
	qsort (index, count, sizeof(index[0]), PlayerSort);

	// print information
	large[0] = 0;

	for (i = 0 ; i < count ; i++)
	{
		Com_sprintf (small, sizeof(small), "%3i %s\n",
			game.clients[index[i]].ps.stats[STAT_FRAGS],
			game.clients[index[i]].pers.netname);
		if (strlen (small) + strlen(large) > sizeof(large) - 100 )
		{	// can't print all of them in one packet
			strcat (large, "...\n");
			break;
		}
		strcat (large, small);
	}

	gi.cprintf (ent, PRINT_HIGH, "%s\n%i players\n", large, count);
}

/*
=================
Cmd_Wave_f
=================
*/
void Cmd_Wave_f (edict_t *ent)
{
	int		i;

	i = atoi (gi.argv(1));

	// can't wave when ducked
	if (ent->client->ps.pmove.pm_flags & PMF_DUCKED)
		return;

	if (ent->client->anim_priority > ANIM_WAVE)
		return;

	ent->client->anim_priority = ANIM_WAVE;

	switch (i)
	{
	case 0:
		gi.cprintf (ent, PRINT_HIGH, "flipoff\n");
		ent->s.frame = FRAME_flip01-1;
		ent->client->anim_end = FRAME_flip12;
		break;
	case 1:
		gi.cprintf (ent, PRINT_HIGH, "salute\n");
		ent->s.frame = FRAME_salute01-1;
		ent->client->anim_end = FRAME_salute11;
		break;
	case 2:
		gi.cprintf (ent, PRINT_HIGH, "taunt\n");
		ent->s.frame = FRAME_taunt01-1;
		ent->client->anim_end = FRAME_taunt17;
		break;
	case 3:
		gi.cprintf (ent, PRINT_HIGH, "wave\n");
		ent->s.frame = FRAME_wave01-1;
		ent->client->anim_end = FRAME_wave11;
		break;
	case 4:
	default:
		gi.cprintf (ent, PRINT_HIGH, "point\n");
		ent->s.frame = FRAME_point01-1;
		ent->client->anim_end = FRAME_point12;
		break;
	}
}

/*
==================
Cmd_Say_f
==================
*/
void Cmd_Say_f (edict_t *ent, qboolean team, qboolean arg0)
{
	int		i, j;
	edict_t	*other;
	char	*p;
	char	text[2048];
	gclient_t *cl;

	if (gi.argc () < 2 && !arg0)
		return;

	if (!((int)(dmflags->value) & (DF_MODELTEAMS | DF_SKINTEAMS)))
		team = false;

	if (team)
		Com_sprintf (text, sizeof(text), "(%s): ", ent->client->pers.netname);
	else
		Com_sprintf (text, sizeof(text), "%s: ", ent->client->pers.netname);

	if (arg0)
	{
		strcat (text, gi.argv(0));
		strcat (text, " ");
		strcat (text, gi.args());
	}
	else
	{
		p = gi.args();

		if (*p == '"')
		{
			p++;
			p[strlen(p)-1] = 0;
		}
		strcat(text, p);
	}

	// don't let text be too long for malicious reasons
	if (strlen(text) > 150)
		text[150] = 0;

	strcat(text, "\n");

	if (flood_msgs->value) {
		cl = ent->client;

        if (level.time < cl->flood_locktill) {
			gi.cprintf(ent, PRINT_HIGH, "You can't talk for %d more seconds\n",
				(int)(cl->flood_locktill - level.time));
            return;
        }
        i = cl->flood_whenhead - flood_msgs->value + 1;
        if (i < 0)
            i = (sizeof(cl->flood_when)/sizeof(cl->flood_when[0])) + i;
		if (cl->flood_when[i] && 
			level.time - cl->flood_when[i] < flood_persecond->value) {
			cl->flood_locktill = level.time + flood_waitdelay->value;
			gi.cprintf(ent, PRINT_CHAT, "Flood protection:  You can't talk for %d seconds.\n",
				(int)flood_waitdelay->value);
            return;
        }
		cl->flood_whenhead = (cl->flood_whenhead + 1) %
			(sizeof(cl->flood_when)/sizeof(cl->flood_when[0]));
		cl->flood_when[cl->flood_whenhead] = level.time;
	}

	if (dedicated->value)
		gi.cprintf(NULL, PRINT_CHAT, "%s", text);

	for (j = 1; j <= game.maxclients; j++)
	{
		other = &g_edicts[j];
		if (!other->inuse)
			continue;
		if (!other->client)
			continue;
		if (team)
		{
			if (!OnSameTeam(ent, other))
				continue;
		}
		gi.cprintf(other, PRINT_CHAT, "%s", text);
	}
}

void Cmd_PlayerList_f(edict_t *ent)
{
	int i;
	char st[80];
	char text[1400];
	edict_t *e2;

	// connect time, ping, score, name
	*text = 0;
	for (i = 0, e2 = g_edicts + 1; i < maxclients->value; i++, e2++) {
		if (!e2->inuse)
			continue;

		sprintf(st, "%02d:%02d %4d %3d %s%s\n",
			(level.framenum - e2->client->resp.enterframe) / 600,
			((level.framenum - e2->client->resp.enterframe) % 600)/10,
			e2->client->ping,
			e2->client->resp.score,
			e2->client->pers.netname,
			e2->client->resp.spectator ? " (spectator)" : "");
		if (strlen(text) + strlen(st) > sizeof(text) - 50) {
			sprintf(text+strlen(text), "And more...\n");
			gi.cprintf(ent, PRINT_HIGH, "%s", text);
			return;
		}
		strcat(text, st);
	}
	gi.cprintf(ent, PRINT_HIGH, "%s", text);
}

//Ryan commands
void Cmd_Stats_f(edict_t* ent)
{
	if (!ent) return; //|| (!ent->client))
	//gi.centerprintf(ent, "STATS\n\nVigor: %i\n", ent->client->pers.vigor);
	//gi.centerprintf(ent, "STATS\nVigor: %i\nEndurance: %i\n", ent->client->pers.vigor, ent->client->pers.endurance);
	//gi.centerprintf(ent, "STATS\nVigor: %i\nEndurance: %i\nMind: %i\n", ent->client->pers.vigor, ent->client->pers.endurance, ent->client->pers.mind);
	gi.centerprintf(ent, "STATS\nVIG:%i EN:%i M:%i POW:%i SKL:%i COM:%i DE:%i\n", game.vigor, game.endurance, game.mind, game.power, game.skill, game.communion, game.darkEssence);//ent->client->pers.communion
}

void Cmd_Vigor5_f(edict_t* ent)
{
	if (!ent) return; //|| (!ent->client))
	ent->client->pers.vigor = 5;
	ent->health = 100 * ent->client->pers.vigor;
	ent->max_health = 100 * ent->client->pers.vigor;
	gi.centerprintf(ent, "New Vigor: %i\n", ent->client->pers.vigor);//prints to center of console?
}
void Cmd_UpgradeVig_f(edict_t* ent)
{
	if (!ent)return;
	if (game.upgradeMult * 200 <= game.darkEssence) {
		game.darkEssence -= (game.upgradeMult * 200);
		game.vigor += 1;
		game.upgradeMult += 1;
		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.dprintf("Upgraded Vigor!\n");
	}
	else {
		gi.dprintf("Not enough dark essence to upgrade\n");
	}
}


void Cmd_UpgradeEnd_f(edict_t* ent)
{
	if (!ent)return;
	if (game.upgradeMult * 200 <= game.darkEssence) {
		game.darkEssence -= (game.upgradeMult * 200);
		game.endurance += 1;
		game.upgradeMult += 1;
		//make edits when stamina is implemented
		game.stamina = 100 + (25 * game.endurance);
		gi.dprintf("Upgraded Endurance!\n");
	}
	else {
		gi.dprintf("Not enough dark essence to upgrade\n");
	}
}

void Cmd_UpgradeM_f(edict_t* ent)
{
	if (!ent)return;
	if (game.upgradeMult * 200 <= game.darkEssence) {
		game.darkEssence -= (game.upgradeMult * 200);
		game.mind += 1;
		game.upgradeMult += 1;
		//make edits when mana is implemented
		gi.dprintf("Upgraded Mind!\n");
		game.mana = 40 + (15 * game.mind);
	}
	else {
		gi.dprintf("Not enough dark essence to upgrade\n");
	}
}

void Cmd_UpgradePow_f(edict_t* ent)
{
	if (!ent)return;
	if (game.upgradeMult * 200 <= game.darkEssence) {
		game.darkEssence -= (game.upgradeMult * 200);
		game.power += 1;
		game.upgradeMult += 1;
		
		gi.dprintf("Upgraded Power!\n");
	}
	else {
		gi.dprintf("Not enough dark essence to upgrade\n");
	}
}

void Cmd_UpgradeSk_f(edict_t* ent)
{
	if (!ent)return;
	if (game.upgradeMult * 200 <= game.darkEssence) {
		game.darkEssence -= (game.upgradeMult * 200);
		game.skill += 1;
		game.upgradeMult += 1;
	
		gi.dprintf("Upgraded Skill!\n");
	}
	else {
		gi.dprintf("Not enough dark essence to upgrade\n");
	}
}

void Cmd_UpgradeCom_f(edict_t* ent)
{
	if (!ent)return;
	if (game.upgradeMult * 200 <= game.darkEssence) {
		game.darkEssence -= (game.upgradeMult * 200);
		game.communion += 1;
		game.upgradeMult += 1;
		//make edits when stamina is implemented
		gi.dprintf("Upgraded Communion!\n");
	}
	else {
		gi.dprintf("Not enough dark essence to upgrade\n");
	}
}

void Cmd_GE_f(edict_t* ent) {
	if (!ent)return;
	game.darkEssence += 5000;
}
//Ryan add paralyze/spells
void Cmd_Paralyze_f(edict_t* ent) {
	if (!ent)return;
	vec3_t	offset, start;
	vec3_t	forward, right, up;//added up

	AngleVectors(ent->client->v_angle, forward, right, up);//now up instead of null

	VectorScale(forward, -2, ent->client->kick_origin);
	ent->client->kick_angles[0] = -1;

	VectorSet(offset, 8, 8, ent->viewheight - 8);
	P_ProjectSource(ent->client, ent->s.origin, offset, forward, right, start);
	
	if (game.mana >= 20) {
		paralyze(ent, start, forward, 0, 400, 0);
		game.mana -= 20;
		gi.centerprintf(ent, "Casted Disable Spell!");
	}
}

void Cmd_Heal_f(edict_t* ent) {
	if (!ent)return;
	if (game.mana >= 17) {
		ent->health += 25 + (4 * game.communion);
		game.mana -= 17;
		gi.centerprintf(ent, "Casted Heal Spell!");
	}
	if (ent->health > ent->max_health) {
		ent->health = ent->max_health;
	}
}
void Cmd_UP_f(edict_t* ent) {
	if (!ent)return;
	if (game.mana >= 22) {
		game.endMult = 2 * game.communion;
		game.checkFirstEnd = 1;
		game.mana -= 22;
		gi.centerprintf(ent, "Casted Undying Perserverence!");
	}
}

void Cmd_PowerBuff_f(edict_t* ent) {
	if (!ent)return;
	if (game.mana >= 33) {
		game.power += (2 + game.communion);
		game.keepPower = 2 + game.communion;
		if (ent->health > 12) {
			ent->health -= 12;
		}
		else {
			ent->health = 1;
		}
		game.checkFirstPBuff = 1;
		game.mana -= 33;
		gi.centerprintf(ent, "Casted Power Buff Spell!");
	}
}

void Cmd_MagicBuff_f(edict_t* ent) {
	if (!ent)return;
	if (game.mana >= 33) {
		game.communion += 4;
		game.keepCommunion = 4;
		if (ent->health > 12) {
			ent->health -= 12;
		}
		else {
			ent->health = 1;
		}
		game.checkFirstCBuff = 1;
		game.mana -= 33;
		gi.centerprintf(ent, "Casted Communion Buff Spell!");
	}
}

//Ryan make armor sets - armor, helm, and boots
//Boots
void Cmd_BotG_f(edict_t* ent) {
	if (!ent)return;
	if (game.botgEquipped) {
		game.vigor -= 1;
		game.endurance -= 1;
		game.power -= 1;
		game.skill -= 1;
		game.communion -= 1;
		game.mind -= 1;
		game.aotgMult -= 1;
		game.botgEquipped = 0;
		game.bootSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		game.stamina = 100 + (25 * game.endurance);
		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Unequipped Boots of the Gods");
		return;
	}
	if (!game.bootSlotTaken) {
		game.botgEquipped = 1;
		game.vigor += 1;
		game.endurance += 1;
		game.power += 1;
		game.skill += 1;
		game.communion += 1;
		game.mind += 1;
		game.aotgMult += 1;
		game.bootSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		game.stamina = 100 + (25 * game.endurance);
		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Equipped Boots of the Gods");
		return;
	}
	else {
		gi.centerprintf(ent, "Boots slot is taken.");
	}
}

void Cmd_BarbBoots_f(edict_t* ent) {
	if (!ent)return;
	if (game.bbEquipped) {
		game.power -= 2;
		game.vigor -= 1;
		game.bbEquipped = 0;
		game.bootSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Unequipped the Barbarian Boots");
		return;
	}
	if (!game.bootSlotTaken) {
		game.bbEquipped = 1;
		game.power += 2;
		game.vigor += 1;
		game.bootSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Equipped the Barbarian Boots");
		return;
	}
	else {
		gi.centerprintf(ent, "Boots slot is taken.");
	}
}

void Cmd_MageBoots_f(edict_t* ent) {
	if (!ent)return;
	if (game.mbEquipped) {
		game.communion -= 2;
		game.mind -= 1;
		game.mbEquipped = 0;
		game.bootSlotTaken = 0;

		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Unequipped the Mage Boots");
		return;
	}
	if (!game.bootSlotTaken) {
		game.mbEquipped = 1;
		game.communion += 2;
		game.mind += 1;
		game.bootSlotTaken = 1;

		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Equipped the Mage Boots");
		return;
	}
	else {
		gi.centerprintf(ent, "Boots slot is taken.");
	}
}

void Cmd_SuperBoots_f(edict_t* ent) {
	if (!ent)return;
	if (game.sbEquipped) {
		game.vigor -= 3;
		game.sbEquipped = 0;
		game.bootSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Unequipped the Super Boots");
		return;
	}
	if (!game.bootSlotTaken) {
		game.sbEquipped = 1;
		game.vigor += 3;
		game.bootSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Equipped the Super Boots");
		return;
	}
	else {
		gi.centerprintf(ent, "Boots slot is taken.");
	}
}

//Armor
void Cmd_AotG_f(edict_t* ent) {
	if (!ent)return;
	if (game.aotgEquipped) {
		game.vigor -= 2;
		game.endurance -= 2;
		game.power -= 2;
		game.skill -= 2;
		game.communion -= 2;
		game.mind -= 2;
		game.aotgMult -= 2;
		game.aotgEquipped = 0;
		game.armorSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		game.stamina = 100 + (25 * game.endurance);
		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Unequipped Armor of the Gods");
		return;
	}
	if (!game.armorSlotTaken) {
		game.aotgEquipped = 1;
		game.vigor += 2;
		game.endurance += 2;
		game.power += 2;
		game.skill += 2;
		game.communion += 2;
		game.mind += 2;
		game.aotgMult += 2;
		game.armorSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		game.stamina = 100 + (25 * game.endurance);
		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Equipped Armor of the Gods");
		return;
	}
	else {
		gi.centerprintf(ent, "Armor slot is taken.");
	}
}

void Cmd_BarbArmor_f(edict_t* ent) {
	if (!ent)return;
	if (game.baEquipped) {
		game.power -= 3;
		game.vigor -= 2;
		game.baEquipped = 0;
		game.armorSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Unequipped the Barbarian Armor");
		return;
	}
	if (!game.armorSlotTaken) {
		game.baEquipped = 1;
		game.power += 3;
		game.vigor += 2;
		game.armorSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Equipped the Barbarian Armor");
		return;
	}
	else {
		gi.centerprintf(ent, "Armor slot is taken.");
	}
}

void Cmd_MageRobes_f(edict_t* ent) {
	if (!ent)return;
	if (game.mrEquipped) {
		game.communion -= 3;
		game.mind -= 2;
		game.mrEquipped = 0;
		game.armorSlotTaken = 0;

		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Unequipped the Mage Robes");
		return;
	}
	if (!game.armorSlotTaken) {
		game.mrEquipped = 1;
		game.communion += 3;
		game.mind += 2;
		game.armorSlotTaken = 1;

		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Equipped the Mage Robes");
		return;
	}
	else {
		gi.centerprintf(ent, "Armor slot is taken.");
	}
}

void Cmd_SuperArmor_f(edict_t* ent) {
	if (!ent)return;
	if (game.saEquipped) {
		game.vigor -= 5;
		game.saEquipped = 0;
		game.armorSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Unequipped the Super Armor");
		return;
	}
	if (!game.armorSlotTaken) {
		game.saEquipped = 1;
		game.vigor += 5;
		game.armorSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Equipped the Super Armor");
		return;
	}
	else {
		gi.centerprintf(ent, "Armor slot is taken.");
	}
}

//Helms
void Cmd_HotG_f(edict_t* ent) {
	if (!ent)return;
	if (game.hotgEquipped) {
		game.vigor -= 1;
		game.endurance -= 1;
		game.power -= 1;
		game.skill -= 1;
		game.communion -= 1;
		game.mind -= 1;
		game.aotgMult -= 1;
		game.hotgEquipped = 0;
		game.helmSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		game.stamina = 100 + (25 * game.endurance);
		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Unequipped Helm of the Gods");
		return;
	}
	if (!game.helmSlotTaken) {
		game.hotgEquipped = 1;
		game.vigor += 1;
		game.endurance += 1;
		game.power += 1;
		game.skill += 1;
		game.communion += 1;
		game.mind += 1;
		game.aotgMult += 1;
		game.helmSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		game.stamina = 100 + (25 * game.endurance);
		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Equipped Helm of the Gods");
		return;
	}
	else {
		gi.centerprintf(ent, "Helm slot is taken.");
	}
}

void Cmd_BarbHelm_f(edict_t* ent) {
	if (!ent)return;
	if (game.bhEquipped) {
		game.power -= 2;
		game.vigor -= 1;
		game.bhEquipped = 0;
		game.helmSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Unequipped the Barbarian Helm");
		return;
	}
	if (!game.helmSlotTaken) {
		game.bhEquipped = 1;
		game.power += 2;
		game.vigor += 1;
		game.helmSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Equipped the Barbarian Helm");
		return;
	}
	else {
		gi.centerprintf(ent, "Helm slot is taken.");
	}
}

void Cmd_MageHood_f(edict_t* ent) {
	if (!ent)return;
	if (game.mhEquipped) {
		game.communion -= 2;
		game.mind -= 1;
		game.mhEquipped = 0;
		game.helmSlotTaken = 0;

		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Unequipped the Mage Hood");
		return;
	}
	if (!game.helmSlotTaken) {
		game.mhEquipped = 1;
		game.communion += 2;
		game.mind += 1;
		game.helmSlotTaken = 1;

		game.mana = 40 + (15 * game.mind);
		gi.centerprintf(ent, "Equipped the Mage Hood");
		return;
	}
	else {
		gi.centerprintf(ent, "Helm slot is taken.");
	}
}

void Cmd_SuperHelm_f(edict_t* ent) {
	if (!ent)return;
	if (game.shEquipped) {
		game.vigor -= 3;
		game.shEquipped = 0;
		game.helmSlotTaken = 0;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Unequipped the Super Helm");
		return;
	}
	if (!game.helmSlotTaken) {
		game.shEquipped = 1;
		game.vigor += 3;
		game.helmSlotTaken = 1;

		ent->health = 100 * game.vigor;
		ent->max_health = 100 * game.vigor;
		gi.centerprintf(ent, "Equipped the Super Helm");
		return;
	}
	else {
		gi.centerprintf(ent, "Helm slot is taken.");
	}
}

//Show armor
void Cmd_Armor_f(edict_t* ent) {
	if (!ent)return;
	char helm[20];
	char armor[20];
	char boots[20];
	if (!game.bootSlotTaken) {
		strcpy (boots, "Nothing equipped");//found in above code
	}
	else {
		if (game.botgEquipped)
			strcpy(boots, "Boots of the Gods");
		else if (game.bbEquipped)
			strcpy(boots, "Barbarian Boots");
		else if (game.mbEquipped)
			strcpy(boots, "Mage Boots");
		else
			strcpy(boots, "Super Boots");
	}

	if (!game.armorSlotTaken) {
		strcpy(armor, "Nothing equipped");
	}
	else {
		if (game.aotgEquipped)
			strcpy(armor, "Armor of the Gods");
		else if (game.baEquipped)
			strcpy(armor, "Barbarian Armor");
		else if (game.mrEquipped)
			strcpy(armor, "Mage Robes");
		else
			strcpy(armor, "Super Armor");
	}

	if (!game.helmSlotTaken) {
		strcpy(helm, "Nothing equipped");
	}
	else {
		if (game.hotgEquipped)
			strcpy(helm, "Helm of the Gods");
		else if (game.bhEquipped)
			strcpy(helm, "Barbarian Helm");
		else if (game.mhEquipped)
			strcpy(helm, "Mage Hood");
		else
			strcpy(helm, "Super Helm");
	}
	gi.centerprintf(ent, "Helm: %s\nArmor: %s\nBoots: %s\n", helm, armor, boots);
}

//Ryan check bloodstain stuff
void Cmd_LE_f(edict_t* ent) {
	if (!ent)return;
	gi.centerprintf(ent, "Lost essence: %i", game.lostDE);
}
void Cmd_Retrieve_f(edict_t* ent) {
	if (!ent)return;
	if (game.retrieve) {
		int extrarec = 400 * (game.vigor + game.endurance + game.mind + game.power + game.skill + game.communion - 5);
		game.darkEssence += 2000 + extrarec;
		gi.centerprintf(ent, "Retrieved %i essence", 2000 + extrarec);
		game.retrieve = 0;
	}
	else {
		gi.centerprintf(ent, "Can't retrieve essence");
	}
	//gi.centerprintf(ent, "Lost essence: %i", game.lostDE);
}

/*
=================
ClientCommand
=================
*/
void ClientCommand (edict_t *ent)
{
	char	*cmd;

	if (!ent->client)
		return;		// not fully in game yet

	cmd = gi.argv(0);

	if (Q_stricmp (cmd, "players") == 0)
	{
		Cmd_Players_f (ent);
		return;
	}
	if (Q_stricmp (cmd, "say") == 0)
	{
		Cmd_Say_f (ent, false, false);
		return;
	}
	if (Q_stricmp (cmd, "say_team") == 0)
	{
		Cmd_Say_f (ent, true, false);
		return;
	}
	if (Q_stricmp (cmd, "score") == 0)
	{
		Cmd_Score_f (ent);
		return;
	}
	if (Q_stricmp (cmd, "help") == 0)
	{
		Cmd_Help_f (ent);
		return;
	}

	if (level.intermissiontime)
		return;

	if (Q_stricmp (cmd, "use") == 0)
		Cmd_Use_f (ent);
	else if (Q_stricmp (cmd, "drop") == 0)
		Cmd_Drop_f (ent);
	else if (Q_stricmp (cmd, "give") == 0)
		Cmd_Give_f (ent);
	else if (Q_stricmp (cmd, "god") == 0)
		Cmd_God_f (ent);
	else if (Q_stricmp (cmd, "notarget") == 0)
		Cmd_Notarget_f (ent);
	else if (Q_stricmp (cmd, "noclip") == 0)
		Cmd_Noclip_f (ent);
	else if (Q_stricmp (cmd, "inven") == 0)
		Cmd_Inven_f (ent);
	else if (Q_stricmp (cmd, "invnext") == 0)
		SelectNextItem (ent, -1);
	else if (Q_stricmp (cmd, "invprev") == 0)
		SelectPrevItem (ent, -1);
	else if (Q_stricmp (cmd, "invnextw") == 0)
		SelectNextItem (ent, IT_WEAPON);
	else if (Q_stricmp (cmd, "invprevw") == 0)
		SelectPrevItem (ent, IT_WEAPON);
	else if (Q_stricmp (cmd, "invnextp") == 0)
		SelectNextItem (ent, IT_POWERUP);
	else if (Q_stricmp (cmd, "invprevp") == 0)
		SelectPrevItem (ent, IT_POWERUP);
	else if (Q_stricmp (cmd, "invuse") == 0)
		Cmd_InvUse_f (ent);
	else if (Q_stricmp (cmd, "invdrop") == 0)
		Cmd_InvDrop_f (ent);
	else if (Q_stricmp (cmd, "weapprev") == 0)
		Cmd_WeapPrev_f (ent);
	else if (Q_stricmp (cmd, "weapnext") == 0)
		Cmd_WeapNext_f (ent);
	else if (Q_stricmp (cmd, "weaplast") == 0)
		Cmd_WeapLast_f (ent);
	else if (Q_stricmp (cmd, "kill") == 0)
		Cmd_Kill_f (ent);
	else if (Q_stricmp (cmd, "putaway") == 0)
		Cmd_PutAway_f (ent);
	else if (Q_stricmp (cmd, "wave") == 0)
		Cmd_Wave_f (ent);
	else if (Q_stricmp(cmd, "playerlist") == 0)
		Cmd_PlayerList_f(ent);
	else if (Q_stricmp(cmd, "stats") == 0)
		Cmd_Stats_f(ent);
	else if (Q_stricmp(cmd, "upgradeVigor") == 0)
		Cmd_UpgradeVig_f(ent);
	else if (Q_stricmp(cmd, "upgradeEndurance") == 0)
		Cmd_UpgradeEnd_f(ent);
	else if (Q_stricmp(cmd, "upgradeMind") == 0)
		Cmd_UpgradeM_f(ent);
	else if (Q_stricmp(cmd, "upgradePower") == 0)
		Cmd_UpgradePow_f(ent);
	else if (Q_stricmp(cmd, "upgradeSkill") == 0)
		Cmd_UpgradeSk_f(ent);
	else if (Q_stricmp(cmd, "upgradeCommunion") == 0)
		Cmd_UpgradeCom_f(ent);
	else if (Q_stricmp(cmd, "ge") == 0)
		Cmd_GE_f(ent);
	else if (Q_stricmp(cmd, "paralyze") == 0)
		Cmd_Paralyze_f(ent);
	else if (Q_stricmp(cmd, "heal") == 0)
		Cmd_Heal_f(ent);
	else if (Q_stricmp(cmd, "undyingPerserverence") == 0)
		Cmd_UP_f(ent);
	else if (Q_stricmp(cmd, "powerBuff") == 0)
		Cmd_PowerBuff_f(ent);
	else if (Q_stricmp(cmd, "communionBuff") == 0)
		Cmd_MagicBuff_f(ent);
	else if (Q_stricmp(cmd, "BotG") == 0)
		Cmd_BotG_f(ent);
	else if (Q_stricmp(cmd, "BarbarianBoots") == 0)
		Cmd_BarbBoots_f(ent);
	else if (Q_stricmp(cmd, "MageBoots") == 0)
		Cmd_MageBoots_f(ent);
	else if (Q_stricmp(cmd, "SuperBoots") == 0)
		Cmd_SuperBoots_f(ent);
	else if (Q_stricmp(cmd, "AotG") == 0)
		Cmd_AotG_f(ent);
	else if (Q_stricmp(cmd, "BarbarianArmor") == 0)
		Cmd_BarbArmor_f(ent);
	else if (Q_stricmp(cmd, "MageRobes") == 0)
		Cmd_MageRobes_f(ent);
	else if (Q_stricmp(cmd, "SuperArmor") == 0)
		Cmd_SuperArmor_f(ent);
	else if (Q_stricmp(cmd, "HotG") == 0)
		Cmd_HotG_f(ent);
	else if (Q_stricmp(cmd, "BarbarianHelm") == 0)
		Cmd_BarbHelm_f(ent);
	else if (Q_stricmp(cmd, "MageHood") == 0)
		Cmd_MageHood_f(ent);
	else if (Q_stricmp(cmd, "SuperHelm") == 0)
		Cmd_SuperHelm_f(ent);
	else if (Q_stricmp(cmd, "armor") == 0)
		Cmd_Armor_f(ent);
	else if (Q_stricmp(cmd, "le") == 0)
		Cmd_LE_f(ent);
	else if (Q_stricmp(cmd, "retrieve") == 0)
		Cmd_Retrieve_f(ent);
	else	// anything that doesn't match a command will be a chat
		Cmd_Say_f (ent, false, true);
}
