# TCG GB Sounds music correlation (Phase 4C)

This document is the exact correlation table for the GB Sounds addendum of Phase 4C.

## Contract

- **Only GB Sounds (the HnS GB Player item `ITEM_GB_PLAYER`, called `ITEM_GB_SOUNDS` in
  the addendum) selects this mapping.** `src/item_use.c` enters `Task_UseGBPlayer` only for
  `ITEM_GB_PLAYER`; using it toggles `FLAG_SYS_GBS_ENABLED` and restores the map music;
  `src/m4a.c` calls `GetSong(songID, gbsEnabled)` with that flag. `GetSong` only searches
  `gGBSSongTable` when `gbsEnabled` is true.
- **GB Sounds OFF:** `GetSong` returns `&gSongTable[songID]`; standard HnS overworld and
  battle music is untouched in every context.
- **GB Sounds ON:** every live HnS music ID, including Johto/Kanto town, route, dungeon,
  facility, encounter, battle, legendary, victory, fanfare, title, credits, radio, and
  menu music, resolves to one of the ported Pokémon TCG GBS tracks in
  `sound/songs/tcg/`. Legacy Hoenn/Alola/Sinjoh/Sinnoh tracks and unused table entries are
  also mapped to a TCG track so GB Sounds ON never silently falls back to standard HnS music.
- `gSongTable` (the standard track table) is not modified by this mapping. The TCG tracks
  are built from `sound/songs/tcg/*.s`; `GetSong` resolves them through the existing GBS
  interpreter (`src/gbs.c`) and CGB hardware channels.
- `MUS_DUMMY` (silence/restart sentinel), `MUS_NONE` (no music), and `MUS_ROUTE118` (map-
  section sentinel resolved before playback) are intentionally not mapped.

## Correlation table

The table is kept in the same order and is generated from the same data as
`sound/song_table.inc`; `test/tcg_host` verifies the two stay in sync.

| HnS constant | Context / when played | TCG track (`gGBSSongTable` header) | Player |
|:--|:--|:--|:--|
| **Fanfares and short jingles** | | | |
| `MUS_LEVEL_UP` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_LEVEL_UP` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HEAL` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_HEAL` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_HEAL` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_EVOLUTION_INTRO` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_SLOTS_WIN` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_LETS_GO_TOGETHER` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_POKEATHLON_READY` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `SE_FASTER_JOY_HEAL` | Pokemon Center "Even Faster Joy" heal cue (dedicated ID so Morning Sun move SFX is untouched) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_CAUGHT` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_CAUGHT` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_CAUGHT` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_CAUGHT_INTRO` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_EVOLVED` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_EVOLVED` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_ITEM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_ITEM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_TMHM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_TMHM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_BERRY` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_BERRY` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_EGG` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_KEY_ITEM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_OBTAIN_KEY_ITEM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_B_POINTS` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_B_POINTS` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_ACCESSORY` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_ARCADE_POINTS` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_CASTLE_POINTS` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_RECEIVE_POKEMON` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_REGISTER_MATCH_CALL` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_POKEGEAR_REGISTERED` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_BADGE` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_BADGE` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_SYMBOL` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_DEX_RATING` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_BUG_CONTEST_1ST_PLACE` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_BUG_CONTEST_2ND_PLACE` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_BUG_CONTEST_3RD_PLACE` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_POKEATHLON_1ST_PLACE` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_AWAKEN_LEGEND` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_DEX_RATING_1` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_DEX_RATING_2` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_DEX_RATING_3` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_DEX_RATING_4` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_DEX_RATING_5` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_DEX_RATING_6` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_GAME_CORNER_WIN` | Game Corner jackpot / winner jingle | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SLOTS_JACKPOT` | major jackpot / tournament win fanfare | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_CONTEST_WINNER` | major jackpot / tournament win fanfare | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_MOVE_DELETED` | dramatic one-shot sting (move deleted / minigame over) | `mus_tcg_sting_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_MOVE_DELETED` | dramatic one-shot sting (move deleted / minigame over) | `mus_tcg_sting_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_CARD_FLIP_GAME_OVER` | dramatic one-shot sting (move deleted / minigame over) | `mus_tcg_sting_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_TOO_BAD` | failure / too-bad sting | `mus_tcg_matchloss_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_PHOTO` | card pop / photo / minigame / flute cue | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_POKE_FLUTE` | card pop / photo / minigame / flute cue | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_CARD_FLIP` | card pop / photo / minigame / flute cue | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_WIN_MINIGAME` | card pop / photo / minigame / flute cue | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_POKE_JUMP` | minigame / Pichu / Azure Flute cue | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_BERRY_PICK` | minigame / Pichu / Azure Flute cue | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SPIKY_EARED_PICHU` | minigame / Pichu / Azure Flute cue | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_AZURE_FLUTE` | minigame / Pichu / Azure Flute cue | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_GAME_FREAK` | short logo / radio jingle | `mus_tcg_boop_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_JINGLE` | short logo / radio jingle | `mus_tcg_boop_Header` | `MUSIC_PLAYER_BGM` |
| **Title, intro, menus and credits** | | | |
| `MUS_TITLE` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_TITLE` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_TITLE` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_INTRO` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_NEW_GAME_INTRO` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_INTRO` | Johto game intro (alternate TCG1 title composition) | `mus_tcg_titlescreen_tcg1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_NEW_GAME` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_NEW_GAME_INSTRUCT` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_NEW_GAME_EXIT` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_OAK_LAB` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_UNION_ROOM` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_NET_CENTER` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_C_COMM_CENTER` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_TEACHY_TV_SHOW` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_TEACHY_TV_MENU` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_WIFI_PLAZA` | new-game speech / lab / menu / link-room / Teachy TV / Wi-Fi Plaza loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_MYSTERY_GIFT` | Mystery Gift / deck machine / Pokewalker menu loop | `mus_tcg_deckmachine_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_MYSTERY_GIFT` | Mystery Gift / deck machine / Pokewalker menu loop | `mus_tcg_deckmachine_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEWALKER` | Mystery Gift / deck machine / Pokewalker menu loop | `mus_tcg_deckmachine_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_FOLLOW_ME` | pause/menu, help or gentle event loop (Follow Me / radio lullaby / Poke Flute) | `mus_tcg_pausemenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_FOLLOW_ME` | pause/menu, help or gentle event loop (Follow Me / radio lullaby / Poke Flute) | `mus_tcg_pausemenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_LULLABY` | pause/menu, help or gentle event loop (Follow Me / radio lullaby / Poke Flute) | `mus_tcg_pausemenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_POKE_FLUTE` | pause/menu, help or gentle event loop (Follow Me / radio lullaby / Poke Flute) | `mus_tcg_pausemenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HELP` | pause/menu, help or gentle event loop (Follow Me / radio lullaby / Poke Flute) | `mus_tcg_pausemenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HALL_OF_FAME` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_HALL_OF_FAME` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_HALL_OF_FAME` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HALL_OF_FAME_ROOM` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_BELL_TOWER` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_HALL_OF_ORIGIN` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_HO_OH_APPEARS` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CREDITS` | credits / ending | `mus_tcg_credits_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CREDITS` | credits / ending | `mus_tcg_credits_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CREDITS` | credits / ending | `mus_tcg_credits_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_END` | credits / ending | `mus_tcg_credits_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_END` | end-of-credits / alternate TCG1 credits cue | `mus_tcg_credits_tcg1_Header` | `MUSIC_PLAYER_BGM` |
| **Johto and Kanto towns and routes** | | | |
| `MUS_HG_NEW_BARK` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CHERRYGROVE` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VIOLET` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_AZALEA` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_GOLDENROD` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ECRUTEAK` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CIANWOOD` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_PALLET` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_PEWTER` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CERULEAN` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE1` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE29` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE38` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_PALLET` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_PEWTER` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROUTE1` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_123` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SLOW_PALLET` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_GSC_PEWTER` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_GSC_ROUTE38` | HnS route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VERMILION` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VERMILLION` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CYCLING` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CYCLING` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CYCLING` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SURF` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SURF` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SURF` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SS_AQUA` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SS_ANNE` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SAILING` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_MAGNET_TRAIN` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CABLE_CAR` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_ROUTE` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_LIGHTHOUSE` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE24` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE30` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE34` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VIRIDIAN_FOREST` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_NATIONAL_PARK` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_BUG_CATCHING_CONTEST` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SAFARI_ZONE` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SAFARI_ZONE_GATE` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SPROUT_TOWER` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_DANCE_THEATER` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_KIMONO_GIRL_DANCE` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_KIMONO_GIRL` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_FUCHSIA` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VIRIDIAN_FOREST` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROUTE24` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_45` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_PETALBURG_WOODS` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_FORTREE` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE3` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE47` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_UNION_CAVE` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROCK_TUNNEL` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_MT_MOON_SQUARE` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROUTE3` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_MT_MOON` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_67` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_CAVE` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_LAVENDER` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CINNABAR` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_BURNED_TOWER` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_LAVENDER` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CINNABAR` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_POKE_TOWER` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ABANDONED_SHIP` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_MT_PYRE` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_MT_PYRE_EXTERIOR` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE11` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE26` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE42` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ICE_PATH` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_ROAD` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RUINS_OF_ALPH` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROUTE11` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VICTORY_ROAD` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_DUNGEON` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SINJOU_RUINS` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_SNOWPOINT_DAY` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_SNOWPOINT_NIGHT` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_ROUTE216_DAY` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_ROUTE216_NIGHT` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_MT_CORONET` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_LAKE_CAVERNS` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_STARK_MOUNTAIN` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CAVE_OF_ORIGIN` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SEALED_CHAMBER` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_MT_CHIMNEY` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_TRICK_HOUSE` | late-game / deep cave / snow / ruin loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_DRAGONS_DEN` | late-game stronghold / Dragon Shrine / Pokemon League / mansion / Spear Pillar loop | `mus_tcg_grcastle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEMON_LEAGUE` | late-game stronghold / Dragon Shrine / Pokemon League / mansion / Spear Pillar loop | `mus_tcg_grcastle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_POKE_MANSION` | late-game stronghold / Dragon Shrine / Pokemon League / mansion / Spear Pillar loop | `mus_tcg_grcastle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_SPEAR_PILLAR` | late-game stronghold / Dragon Shrine / Pokemon League / mansion / Spear Pillar loop | `mus_tcg_grcastle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CLAIR` | late-game stronghold / Dragon Shrine / Pokemon League / mansion / Spear Pillar loop | `mus_tcg_grcastle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_TEAM_ROCKET_HQ` | villain base / Rocket takeover loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROCKET_TAKEOVER` | villain base / Rocket takeover loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROCKET_HIDEOUT` | villain base / Rocket takeover loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SILPH` | villain base / Rocket takeover loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_AQUA_MAGMA_HIDEOUT` | villain base / Rocket takeover loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| **Facilities, labs, gyms and indoor hubs** | | | |
| `MUS_HG_POKE_CENTER` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_POKE_CENTER` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_POKE_CENTER` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKE_MART` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_POKE_MART` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CELADON` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CELADON` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_GYM` | Johto and Kanto Gym loop | `mus_tcg_club2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_GYM` | Johto and Kanto Gym loop | `mus_tcg_club2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_GYM` | Johto and Kanto Gym loop | `mus_tcg_club2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ELM_LAB` | laboratory / school / radio variety loop | `mus_tcg_club3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_BIRCH_LAB` | laboratory / school / radio variety loop | `mus_tcg_club3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SCHOOL` | laboratory / school / radio variety loop | `mus_tcg_club3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_VARIETY` | laboratory / school / radio variety loop | `mus_tcg_club3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_OAK` | Professor Oak / collector / Oak radio talk loop | `mus_tcg_ishihara_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_OAK` | Professor Oak / collector / Oak radio talk loop | `mus_tcg_ishihara_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_OAK` | Professor Oak / collector / Oak radio talk loop | `mus_tcg_ishihara_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_OCEANIC_MUSEUM` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SOOTOPOLIS` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ETHAN` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_LYRA` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_MARCH` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| **Battle Frontier, contests and Trainer Hill** | | | |
| `MUS_LILYCOVE_MUSEUM` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_TOWER_RS` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_TOWER` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_FRONTIER` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_DOME_LOBBY` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_HALL` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_TOWER` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_TOWER_RECEPTION` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_UNOWN` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_ARENA` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_DOME` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_PALACE` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_PIKE` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_FACTORY` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_PYRAMID` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_PYRAMID_TOP` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_FACTORY` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_ARCADE` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_CASTLE` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_TRAINER_TOWER` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CONTEST` | contest / challenge cup / Bug Catching Contest preparation loop | `mus_tcg_grchallengecup_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CONTEST_LOBBY` | contest / challenge cup / Bug Catching Contest preparation loop | `mus_tcg_grchallengecup_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_BUG_CONTEST_PREP` | contest / challenge cup / Bug Catching Contest preparation loop | `mus_tcg_grchallengecup_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CONTEST_RESULTS` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LINK_CONTEST_P1` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LINK_CONTEST_P2` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LINK_CONTEST_P3` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LINK_CONTEST_P4` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_LOBBY` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_START` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_BEFORE` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_EVENT` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_FINALS` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_RESULTS` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_END` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_WINNER` | Pokeathlon / Trainer Hill winner loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| **Events, radio and side areas** | | | |
| `MUS_HG_EUSINE` | Eusine / Follow Me overworld event loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_FOLLOW_ME_1` | Eusine / Follow Me overworld event loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_FOLLOW_ME_2` | Eusine / Follow Me overworld event loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RIVAL_EXIT` | rival departure / post-battle cue | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_RIVAL_EXIT` | rival departure / post-battle cue | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_LUGIA_APPEARS` | Lugia cave event loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_ROCKET` | Team Rocket radio station loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_BUENA` | Buena radio password station loop | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_ROUTE101` | radio Hoenn/Sinnoh route station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_ROUTE201` | radio Hoenn/Sinnoh route station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| **Encounter stings** | | | |
| `MUS_RG_ENCOUNTER_GIRL` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_JIGGLYPUFF` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_GIRL_1` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_GIRL` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_FEMALE` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_GIRL_2` | Kimono Girl / second female encounter jingle | `mus_tcg_imakunired_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_KIMONO_GIRL` | Kimono Girl / second female encounter jingle | `mus_tcg_imakunired_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_BOY` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_BOY_1` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_MALE` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_RICH` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_HIKER` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_COOL` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_TWINS` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_INTERVIEWER` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_SWIMMER` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_BOY_2` | second trainer-class encounter jingle | `mus_tcg_matchstartclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_SAGE` | Sage / Elite Four / Champion encounter jingle | `mus_tcg_matchstartgrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_INTENSE` | Sage / Elite Four / Champion encounter jingle | `mus_tcg_matchstartgrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_ELITE_FOUR` | Sage / Elite Four / Champion encounter jingle | `mus_tcg_matchstartgrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_CHAMPION` | Sage / Elite Four / Champion encounter jingle | `mus_tcg_matchstartgrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_SUSPICIOUS_1` | suspicious figure / Deoxys encounter jingle | `mus_tcg_matchstartgrexecs_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_SUSPICIOUS_2` | suspicious figure / Deoxys encounter jingle | `mus_tcg_matchstartgrexecs_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_DEOXYS` | suspicious figure / Deoxys encounter jingle | `mus_tcg_matchstartgrexecs_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_SUSPICIOUS` | suspicious figure / Deoxys encounter jingle | `mus_tcg_matchstartgrexecs_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_ROCKET` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_ROCKET` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_INTRO_FIGHT` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_INTRO_BATTLE` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_AQUA` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_MAGMA` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_LEGEND_APPEARS` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RAYQUAZA_APPEARS` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_GYM_LEADER` | Gym Leader encounter jingle | `mus_tcg_matchstartgrleader_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_RIVAL` | Rival / Brendan / May encounter jingle | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_RIVAL` | Rival / Brendan / May encounter jingle | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_BRENDAN` | Rival / Brendan / May encounter jingle | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_MAY` | Rival / Brendan / May encounter jingle | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| **Wild, trainer, leader, rival and boss battles** | | | |
| `MUS_HG_VS_WILD` | Johto / standard wild battle loop | `mus_tcg_duelthemeclubmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_WILD` | Johto / standard wild battle loop | `mus_tcg_duelthemeclubmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_WILD` | Johto / standard wild battle loop | `mus_tcg_duelthemeclubmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_WILD_KANTO` | Kanto / Alola post-game wild battle loop | `mus_tcg_duelthemegrmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_TRAINER` | Johto / Kanto / link trainer battle loop and Trainer radio | `mus_tcg_duelthemeclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_TRAINER_KANTO` | Johto / Kanto / link trainer battle loop and Trainer radio | `mus_tcg_duelthemeclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_TRAINER` | Johto / Kanto / link trainer battle loop and Trainer radio | `mus_tcg_duelthemeclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_TRAINER` | Johto / Kanto / link trainer battle loop and Trainer radio | `mus_tcg_duelthemeclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_TRAINER` | Johto / Kanto / link trainer battle loop and Trainer radio | `mus_tcg_duelthemeclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_GYM_LEADER` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_GYM_LEADER_KANTO` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_RIVAL` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_GYM_LEADER` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_GYM_LEADER` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_RIVAL` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_ELITE_FOUR` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_ROCKET` | Team Rocket / villain boss duel loop | `mus_tcg_duelthemegrleader_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_AQUA_MAGMA` | Team Rocket / villain boss duel loop | `mus_tcg_duelthemegrleader_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_AQUA_MAGMA_LEADER` | Team Rocket / villain boss duel loop | `mus_tcg_duelthemegrleader_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_CHAMPION` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_CHAMPION` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_CHAMPION` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_FRONTIER_BRAIN` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_FRONTIER_BRAIN` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_SUICUNE` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_ENTEI` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_RAIKOU` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_HO_OH` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_LUGIA` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_KYOGRE_GROUDON` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_ARCEUS` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_KYOGRE_GROUDON` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_REGI` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_MEW` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_RAYQUAZA` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_DEOXYS` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_MEWTWO` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_LEGEND` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_C_VS_LEGEND_BEAST` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| **Victory music** | | | |
| `MUS_VICTORY_WILD` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_WILD` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VICTORY_WILD` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_TRAINER` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_TRAINER` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VICTORY_TRAINER` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_AQUA_MAGMA` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_GYM_LEADER` | Gym Leader / Elite Four / Champion / Frontier Brain major victory | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_GYM_LEADER` | Gym Leader / Elite Four / Champion / Frontier Brain major victory | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VICTORY_GYM_LEADER` | Gym Leader / Elite Four / Champion / Frontier Brain major victory | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_LEAGUE` | Gym Leader / Elite Four / Champion / Frontier Brain major victory | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_FRONTIER_BRAIN` | Gym Leader / Elite Four / Champion / Frontier Brain major victory | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| **Evolution, Game Corner and miscellaneous loops** | | | |
| `MUS_EVOLUTION` | evolution / hatching background loop (TCG fanfare2 substitute) | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_EVOLUTION` | evolution / hatching background loop (TCG fanfare2 substitute) | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_EVOLUTION_NO_INTRO` | evolution / hatching background loop (TCG fanfare2 substitute) | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_GAME_CORNER` | Game Corner floor loop | `mus_tcg_gamecenter_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_GAME_CORNER` | Game Corner floor loop | `mus_tcg_gamecenter_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_GAME_CORNER` | Game Corner floor loop | `mus_tcg_gamecenter_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ROULETTE` | Game Corner slots / roulette / power-on loop | `mus_tcg_gamecenterpoweron_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ABNORMAL_WEATHER` | weather / legendary map condition loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_WEATHER_GROUDON` | weather / legendary map condition loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| **Hoenn legacy map tracks (GB Sounds ON stays on TCG music)** | | | |
| `MUS_LITTLEROOT_TEST` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ROUTE101` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ROUTE104` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ROUTE119` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ROUTE120` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ROUTE122` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LITTLEROOT` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_OLDALE` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_PETALBURG` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RUSTBORO` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DEWFORD` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LILYCOVE` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SLATEPORT` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_FALLARBOR` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VERDANTURF` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_EVER_GRANDE` | Hoenn town / route overworld loop mapped to TCG overworld for GB Sounds ON | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ROUTE113` | Hoenn grassy route / Safari Zone loop mapped to TCG fort1 for GB Sounds ON | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SAFARI_ZONE` | Hoenn grassy route / Safari Zone loop mapped to TCG fort1 for GB Sounds ON | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DESERT` | Hoenn desert route loop mapped to TCG fort2 for GB Sounds ON | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ROUTE110` | Hoenn late route / Victory Road loop mapped to TCG fort4 for GB Sounds ON | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_ROAD` | Hoenn late route / Victory Road loop mapped to TCG fort4 for GB Sounds ON | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_UNDERWATER` | Hoenn underwater travel loop mapped to TCG grblimp for GB Sounds ON | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_WFC` | Wi-Fi Connection / Global Terminal / GTS menu loop mapped to TCG pcmainmenu for GB Sounds ON | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_GLOBAL_TERMINAL` | Wi-Fi Connection / Global Terminal / GTS menu loop mapped to TCG pcmainmenu for GB Sounds ON | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_GTS` | Wi-Fi Connection / Global Terminal / GTS menu loop mapped to TCG pcmainmenu for GB Sounds ON | `mus_tcg_pcmainmenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SPIN_TRADE` | Spin Trade menu loop mapped to TCG deckmachine for GB Sounds ON | `mus_tcg_deckmachine_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_WIFI_MINIGAMES` | Wi-Fi Plaza minigames loop mapped to TCG cardpop for GB Sounds ON | `mus_tcg_cardpop_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_WIFI_PARADE` | Wi-Fi Plaza parade loop mapped to TCG challengehall for GB Sounds ON | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
