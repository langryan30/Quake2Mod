Welcome to Mark of the Gods 2! This is a fantasy mod of Quake 2. It is similar to my previous Mark of the Gods project in Quake 4.

One change I added was a stats system that can be upgraded with experience, which is the "dark essence" you gain whenever you kill an enemy. The stats are:
Vigor: affects health (visible in HUD as most left number)
Endurance: Affects how much stamina you have (visible in HUD as middle number)
Mind: Affects how much mana you have (visible in the HUD as the most right number)
Power: Affects damage scaling of large physical weapons
Skill: Affects damage of smaller/more skillful weapons
Communion: Affects damage scaling of magic weapons
Dark Essence is gained whenever you kill an enemy, you can see that different enemies drop different amounts of dark essence that you can use to upgrade these stats
Pull up the stats status with bind e
To upgrade, open the console with ~ and type upgradeStatname. If you have enough DE, it will upgrade

Another change to notice is the weapon changes. All 10 weapons have been modified to be a new fantasy weapon. All weapons are given at the start, so you can scroll through each weapon using the numbers 0-9
Blaster is now Broadsword, scales with skill and uses stamina
Shotgun is now Knight's Claymore, scales with skill and power and uses stamina
Super Shotgun is now Colossal Greatsword, scales with power and uses stamina
Machine Gun is now Lightning Storm, scales with communion and uses mana
Chaingun is now Controlled Lightning Bolts, scales with communion and uses mana
Grenade Launcher is now Gravity Rock Throw, scales with communion and uses mana
Rocket Launcher is now Staff of the Gods, doesn't scale with anything or use mana but brings your health to 5 + Armor of the Gods buff
Hyperblaster is now Bouncing Fireballs, scales with communion and uses mana
Railgun is now Fierce Deity Sword (Energy Greatsword), scales with power and communion and uses stamina and mana
BFG is now Super Fireball, scales with communion and uses lots of mana

I also implemented non-combat spells that consume mana. You can test these by using the assigned binds
z = Heal Spell
x = Undying Perserverance (stamina regens faster)
v = Power Buff
b = Communion Buff
f = Disable Spell (if you hit an enemy with this spell they wont be able to hurt you for a bit)

I also implemented 4 armor sets into the game that do different things. You can pull up the equipped armor menu by pressing j in game. There are 3 parts to each armor set - armor, helm, and boots
To equip, toggle the console and type the following
1. Armor of the Gods: aotg, hotg, botg. Increases all stats and allows you to lose less health when using the Staff of the Gods
2. Barbarian Armor: barbarianarmor, barbarianhelm, barbarianboots. Increases Vigor slightly and Power moderately
3. Mage Robes: magerobes, magehood, mageboots. Increases Mind slightly and Communion moderately
4. Super Armor: superarmor, superhelm, superboots. Increases Vigor moderately

Lastly, there is a dark essence regain system. When you die and respawn at the start of the level, type retrieve into the console and you can gain 2000 dark essence points.

To install the mod, make sure you have a copy of Quake 2. If its from Steam, drag the game files out of Steam and put it in a different folder. Fork and clone this repository. In Visual Studio, open a new project with the compiles quake2.sln. Make sure you have the 2019 version installed so it can compile. Build the game so you get the .dll. Create a new folder in the Quake 2 Folder, and move the dll to that folder. On your desktop, make a shortcut to this folder/exe. Now you should be able to play the mod!
