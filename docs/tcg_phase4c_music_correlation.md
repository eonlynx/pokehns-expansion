# TCG GB Sounds music correlation (Phase 4C)

This document is the exact correlation table for the GB Sounds addendum of Phase 4C.

## Contract

- **Only GB Sounds (the HnS GB Player item `ITEM_GB_PLAYER`, called `ITEM_GB_SOUNDS` in
  the addendum) selects this mapping.** `src/item_use.c` enters `Task_UseGBPlayer` only for
  `ITEM_GB_PLAYER`; using it toggles `FLAG_SYS_GBS_ENABLED` and restores the map music;
  `src/m4a.c:GetSong` uses the untouched non-TCG `gGBSSongTable` outside TCG mode and the
  TCG-specific `gTcgGBSSongTable` only while `Tcg_IsModeEnabled()` is true and
  `gbsEnabled` is set.
- **GB Sounds OFF:** `GetSong` returns `&gSongTable[songID]`; standard HnS overworld and
  battle music is untouched in every context.
- **GB Sounds ON:** the TCG correlations added by the TCG port are kept (all 81
  reference TCG IDs, including TCG-owned fanfares, encounters, battles and the TCG tracks that fit extra HnS
  IDs). For the 144 original HnS GB Sounds mappings that the TCG table did not
  replace, the old HnS GB Sounds track (`gbs_*` in `sound/songs/gbs/`) is preserved
  so GB Sounds ON still substitutes them instead of falling back to standard HnS
  music. All 51 ported TCG GBS tracks are used by the table; remaining IDs use TCG GBS tracks in `sound/songs/tcg/`.
- `gSongTable` (the standard track table) is not modified by this mapping. Both the
  original HnS GB Sounds tracks and the TCG tracks are built from `sound/songs/gbs/`
  and `sound/songs/tcg/`; `GetSong` resolves them through the existing GBS
  interpreter (`src/gbs.c`) and CGB hardware channels.
- `MUS_DUMMY` (silence/restart sentinel), `MUS_NONE` (no music), and `MUS_ROUTE118` (map-
  section sentinel resolved before playback) are intentionally not mapped.

## Correlation table

The table is kept in the same order and is generated from the same data as
`sound/song_table.inc`; `test/tcg_host` verifies the two stay in sync.

| HnS constant | Context / when played | GB Sounds target (`gGBSSongTable` header) | Player |
|:--|:--|:--|:--|
| **Fanfares and short jingles** | | | |
| `MUS_LEVEL_UP` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_LEVEL_UP` | Music that gets played when `playfanfare MUS_LEVEL_UP` is called | `gbs_sfx_levelup_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HEAL` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_HEAL` | Music that gets played when `playfanfare MUS_HEAL` is called | `gbs_healpokemon_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_HEAL` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_EVOLUTION_INTRO` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_SLOTS_WIN` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_LETS_GO_TOGETHER` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_POKEATHLON_READY` | short positive fanfare (level-up / heal / evolution intro / slot win) | `mus_tcg_fanfare1_Header` | `MUSIC_PLAYER_SE2` |
| `SE_FASTER_JOY_HEAL` | GB Sounds ON: original HnS GB Sounds substitution | `gbs_sfx_morningsun_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_CAUGHT` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_CAUGHT` | GB Sounds ON: original HnS GB Sounds substitution | `gbs_successfulcapture_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CAUGHT` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_CAUGHT_INTRO` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_EVOLVED` | capture / evolution fanfare | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_EVOLVED` | Music that gets played when `playfanfare MUS_EVOLVED` is called & when catching a Pokémon | `gbs_sfx_caughtmon_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_ITEM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_ITEM` | Music that gets played when `playfanfare MUS_OBTAIN_ITEM` is called | `gbs_sfx_item_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_TMHM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_TMHM` | Music that gets played when `playfanfare MUS_OBTAIN_TMHM` is called | `gbs_sfx_gettm_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_BERRY` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_BERRY` | Music that gets played when `playfanfare MUS_OBTAIN_BERRY` is called TODO: GBS CONVERSION | `gbs_sfx_item_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_EGG` | Music played when receiving an egg from the Day Care (not Odd Egg) | `gbs_sfx_getegg_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_KEY_ITEM` | Music that gets played when `playfanfare MUS_RG_OBTAIN_KEY_ITEM` is called | `gbs_sfx_keyitem_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_OBTAIN_KEY_ITEM` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_B_POINTS` | Obtain Battle Points Fanfare -> Techically didn't need to be mapped due to how fanfares are handled | `gbs_sfx_getcoin_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_B_POINTS` | Music that gets played when `playfanfare MUS_OBTAIN_B_POINTS` is called | `gbs_sfx_item_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_ACCESSORY` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_ARCADE_POINTS` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_CASTLE_POINTS` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_RECEIVE_POKEMON` | item / TM / berry / egg / points acquisition fanfare | `mus_tcg_boosterpack_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_REGISTER_MATCH_CALL` | PokéNav Phone Number Registered Fanfare -> Techically didn't need to be mapped due to how fanfares are handled | `gbs_sfx_registerphonenumber_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_POKEGEAR_REGISTERED` | Music that gets played when `playfanfare MUS_REGISTER_MATCH_CALL` is called | `gbs_sfx_registerphonenumber_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_BADGE` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_OBTAIN_BADGE` | Music that gets played when `playfanfare MUS_OBTAIN_BADGE` is called | `gbs_sfx_getbadge_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_OBTAIN_SYMBOL` | Obtain Symbol Fanfare TODO: GBS CONVERSION | `gbs_sfx_getbadge_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_RG_DEX_RATING` | badge / symbol / Pokedex rating / contest placement / legendary awakening jingle | `mus_tcg_medal_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_BUG_CONTEST_1ST_PLACE` | Music played when first place is announced in Bug Catching Contest | `gbs_sfx_1stplace_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_BUG_CONTEST_2ND_PLACE` | Music played when second place is announced in Bug Catching Contest | `gbs_sfx_2ndplace_Header` | `MUSIC_PLAYER_SE2` |
| `MUS_HG_BUG_CONTEST_3RD_PLACE` | Music played when third place is announced in Bug Catching Contest | `gbs_sfx_3rdplace_Header` | `MUSIC_PLAYER_SE2` |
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
| `MUS_HG_MOVE_DELETED` | Move Deleter - Blackthorn | `gbs_sfx_movedeleted_Header` | `MUSIC_PLAYER_SE2` |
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
| `MUS_HG_RADIO_JINGLE` | Used by the Radio (Lucky Channel station) | `gbs_pokemonchannel_Header` | `MUSIC_PLAYER_BGM` |
| **Title, intro, menus and credits** | | | |
| `MUS_TITLE` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_TITLE` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_TITLE` | Game Title Screen BGM | `gbs_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_INTRO` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_NEW_GAME_INTRO` | title screen / game intro | `mus_tcg_titlescreen_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_INTRO` | Johto game intro (alternate TCG1 title composition) | `mus_tcg_titlescreen_tcg1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_NEW_GAME` | Oak's Intro Speech BGM | `gbs_mainmenu_Header` | `MUSIC_PLAYER_BGM` |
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
| `MUS_HG_RADIO_LULLABY` | Used by the Radio (Let's All Sing station, odd days) | `gbs_pokemonlullaby_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_POKE_FLUTE` | Used by the Radio & Snorlax wake up event in Vermilion | `gbs_pokeflutechannel_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HELP` | pause/menu, help or gentle event loop (Follow Me / radio lullaby / Poke Flute) | `mus_tcg_pausemenu_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HALL_OF_FAME` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_HALL_OF_FAME` | Hall of Fame Room BGM & Party Hall of Fame slideshow | `gbs_halloffame_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_HALL_OF_FAME` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HALL_OF_FAME_ROOM` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_BELL_TOWER` | Bellchime Trail & Tin Tower BGM | `gbs_tintower_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_HALL_OF_ORIGIN` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_HO_OH_APPEARS` | Hall of Fame / sacred tower / divine appearance | `mus_tcg_hallofhonor_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CREDITS` | credits / ending | `mus_tcg_credits_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CREDITS` | credits / ending | `mus_tcg_credits_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CREDITS` | Credits BGM | `gbs_credits_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_END` | credits / ending | `mus_tcg_credits_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_END` | end-of-credits / alternate TCG1 credits cue | `mus_tcg_credits_tcg1_Header` | `MUSIC_PLAYER_BGM` |
| **Johto and Kanto towns and routes** | | | |
| `MUS_HG_NEW_BARK` | New Bark Town/Houses BGM & Indigo Plateau Teleport Guy | `gbs_newbarktown_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CHERRYGROVE` | Cherrygrove City + Houses & Mahogany Town + Buildings BGM | `gbs_cherrygrovecity_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VIOLET` | Olivine City & Violet City BGM | `gbs_violetcity_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_AZALEA` | Azalea Town/Houses & Blackthorn City/Houses BGM | `gbs_azaleatown_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_GOLDENROD` | Goldenrod City & Houses/Buildings BGM | `gbs_goldenrodcity_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ECRUTEAK` | Ecruteak City & Houses BGM @ TODO: HGSS normal Ecruteak is a new track, the GB Sounds item uses Crystal's music for the town | `gbs_ecruteakcity_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CIANWOOD` | Cianwood City & Houses BGM | `gbs_ecruteakcity_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_PALLET` | Pallet Town/Houses BGM | `gbs_pallettown_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_PEWTER` | Pewter City/Buildings, Saffron City/Buildings, Viridian City/Houses, Power Plant BGM | `gbs_viridiancity_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CERULEAN` | Cerulean City/Buildings & Fuchsia City/Houses BGM | `gbs_hg_cerulean_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE1` | Route 1 (R1) BGM | `gbs_route1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE29` | R29 & R29 Gate BGM | `gbs_route29_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE38` | R38, R38 Gate, R39, R39 Barn/Farm House BGM | `gbs_route37_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_PALLET` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_PEWTER` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROUTE1` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_123` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SLOW_PALLET` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_GSC_PEWTER` | HnS town / route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_GSC_ROUTE38` | HnS route overworld loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VERMILION` | Vermilion City/Houses/Port BGM | `gbs_vermilioncity_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VERMILLION` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CYCLING` | Route 17 (Kanto Bike Path) | `gbs_bicycle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CYCLING` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CYCLING` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SURF` | GB Sounds ON: original HnS GB Sounds substitution | `gbs_surf_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SURF` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SURF` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SS_AQUA` | BGM while aboard the SS Aqua | `gbs_ssaqua_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SS_ANNE` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SAILING` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_MAGNET_TRAIN` | Played when magnet train arrives during event in Goldenrod and Saffron - Would be played during cutscene on magnet train | `gbs_magnettrain_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CABLE_CAR` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_ROUTE` | Kanto ports / surf / cycling / ship / train / lighthouse travel loop | `mus_tcg_grblimp_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_LIGHTHOUSE` | Olivine Lighthouse & Mt Silver (Not exterior entrance or summit) | `gbs_lighthouse_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE24` | R24 & R25 + Bill's House BGM | `gbs_hg_route24_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE30` | R30, R31, R32, R33, R30 Houses, R31 Gate, R32 Gate BGM | `gbs_route30_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE34` | R34, R34 Gate, R34 Daycare, R35, R35 Gate, R36, R36 Gate, R37, R40, R40 Gate, R41, R45, R46, Azalea-Ilex Gate, National Park Gate BGM | `gbs_route36_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VIRIDIAN_FOREST` | Viridian Forest BGM | `gbs_hg_viridian_forest_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_NATIONAL_PARK` | National Park BGM (Not during Bug Catching Contest) | `gbs_nationalpark_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_BUG_CATCHING_CONTEST` | National Park BGM (Bug Catching Contest) | `gbs_bugcatchingcontest_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SAFARI_ZONE` | BGM for Safari Zone areas in Johto Safari Zone | `gbs_hg_safarizone_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SAFARI_ZONE_GATE` | Gates/Indoors for Safari Zones in Kanto & Johto | `gbs_hg_safarizonegate_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_SPROUT_TOWER` | Sprout Tower BGM | `gbs_sprouttower_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_DANCE_THEATER` | Ecruteak City Dance Theather & Saffron Dojo VIP Area | `gbs_dancinghall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_KIMONO_GIRL_DANCE` | BGM when Summoning Lugia & Summon Ho-oh | `gbs_dancinghall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_KIMONO_GIRL` | BGM during Kimono Girl events in Violet City, Goldenrod Underground, Ilex Forest, and Ice Path | `gbs_dancinghall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_FUCHSIA` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VIRIDIAN_FOREST` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROUTE24` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_45` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_PETALBURG_WOODS` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_FORTREE` | grassy / forest / park / Safari Zone / dance-hall loop | `mus_tcg_fort1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE3` | R2-10 + Houses/Gates, R16 + House/Gate, R18-20 + Gates BGM | `gbs_route3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE47` | R47, R48, Cliff Edge Cave & Gate, & Embedded Tower | `gbs_hg_route47_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_UNION_CAVE` | Ruins of Alph Exterior & Lab, Union Cave, Slowpoke Well, Ilex Forest, Mt Moon Cave, Mt Mortar, Whirl Islands, Tohjo Falls BGM | `gbs_unioncave_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROCK_TUNNEL` | Kanto Underground Tunnels & Entrances, Rock Tunnel, Diglett's Cave, Cerulean Cave BGM | `gbs_mtmoon_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_MT_MOON_SQUARE` | BGM in Mt Moon Square (Clefairy nighttime dance area) | `gbs_hg_mt_moon_square_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROUTE3` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_MT_MOON` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_67` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SEVII_CAVE` | rocky cave / mountain / early route loop | `mus_tcg_fort2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_LAVENDER` | Lavender Town/Buildings BGM | `gbs_lavendertown_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CINNABAR` | Cinnabar Island BGM | `gbs_hg_cinnabar_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_BURNED_TOWER` | Burned Tower BGM | `gbs_burnedtower_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_LAVENDER` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CINNABAR` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_POKE_TOWER` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ABANDONED_SHIP` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_MT_PYRE` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_MT_PYRE_EXTERIOR` | haunted / burned / abandoned tower loop | `mus_tcg_fort3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE11` | R11-15 + House/Gate BGM | `gbs_route12_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE26` | R26-28 + Houses & Pokémon League Reception Gate | `gbs_route26_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROUTE42` | R42, R42 Gate, R43, R43 Gates, R44, Lake of Rage + Houses BGM | `gbs_lakeofrage_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ICE_PATH` | Dark Cave, Ice Path, Seafoam Islands (Icy Maps) BGM | `gbs_darkcave_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_ROAD` | Victory Road & Mt Silver Exterior Entrance BGM | `gbs_victoryroad_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RUINS_OF_ALPH` | Ruins of Alph Underground, Puzzle & Reward Chambers, & Word Rooms BGM | `gbs_ruinsofalphinterior_Header` | `MUSIC_PLAYER_BGM` |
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
| `MUS_HG_DRAGONS_DEN` | Dragon's Den BGM | `gbs_dragonsden_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEMON_LEAGUE` | R23, Indigo Plateau, & Pokémon League BGM | `gbs_indigoplateau_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_POKE_MANSION` | late-game stronghold / Dragon Shrine / Pokemon League / mansion / Spear Pillar loop | `mus_tcg_grcastle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_SPEAR_PILLAR` | late-game stronghold / Dragon Shrine / Pokemon League / mansion / Spear Pillar loop | `mus_tcg_grcastle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CLAIR` | BGM once Clair enters the Dragon Shrine after the quiz | `gbs_clair_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_TEAM_ROCKET_HQ` | Rocket Hideout (Mahogany Shop Script) BGM | `gbs_rockethideout_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ROCKET_TAKEOVER` | BGM played in Goldenrod during Rocket Takeover, and Storage and Switches BGM Underground in Goldenrod. | `gbs_rockettheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ROCKET_HIDEOUT` | villain base / Rocket takeover loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_SILPH` | villain base / Rocket takeover loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_AQUA_MAGMA_HIDEOUT` | villain base / Rocket takeover loop | `mus_tcg_groverworld_Header` | `MUSIC_PLAYER_BGM` |
| **Facilities, labs, gyms and indoor hubs** | | | |
| `MUS_HG_POKE_CENTER` | Johto Pokémon Center BGM TODO: Kanto should technically be this | `gbs_pokemoncenter_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_POKE_CENTER` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_POKE_CENTER` | BF Pokémon Center 1F & 2F BGM (HnS uses MUS_HG_POKE_CENTER everywhere else) TODO: GBS CONVERSION | `gbs_pokemoncenter_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKE_MART` | Poké Mart BGM TODO: GBS CONVERSION | `gbs_hg_poke_mart_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_POKE_MART` | BF Mart BGM (HnS uses MUS_HG_POKE_MART everywhere else) TODO: GBS CONVERSION | `gbs_hg_poke_mart_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_CELADON` | Celadon City/Buildings (Not Department Store) BGM | `gbs_celadoncity_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_CELADON` | Pokemon Center / Poke Mart / friendly indoor city hub loop | `mus_tcg_club1_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_GYM` | Johto Gym BGM TODO: Kanto should technically be this | `gbs_gym_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_GYM` | Johto and Kanto Gym loop | `mus_tcg_club2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_GYM` | Johto and Kanto Gym loop | `mus_tcg_club2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ELM_LAB` | Professor Elm's Labratory BGM | `gbs_elmslab_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_BIRCH_LAB` | laboratory / school / radio variety loop | `mus_tcg_club3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SCHOOL` | laboratory / school / radio variety loop | `mus_tcg_club3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_VARIETY` | laboratory / school / radio variety loop | `mus_tcg_club3_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_OAK` | Professor Oak's Labratory, Professor Oak events in Olivine Port & Mr. Pokémon's House | `gbs_profoak_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_OAK` | Professor Oak / collector / Oak radio talk loop | `mus_tcg_ishihara_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_OAK` | Used by the Radio | `gbs_profoakspokemontalk_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_OCEANIC_MUSEUM` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_SOOTOPOLIS` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ETHAN` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_LYRA` | Alola / Sinjoh island route or character / radio station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_MARCH` | Used by the Radio (Pokémon Music station; also Let's All Sing on even days) | `gbs_pokemonmarch_Header` | `MUSIC_PLAYER_BGM` |
| **Battle Frontier, contests and Trainer Hill** | | | |
| `MUS_LILYCOVE_MUSEUM` | Location - Battle Frontier Ranking Hall TODO: GBS CONVERSION | `gbs_mus_lilycove_museum_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_TOWER_RS` | Battle Frontier Lounges, Exchange, Reception, Scotts House BGM TODO: GBS CONVERSION | `gbs_battletowerlobby_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_TOWER` | BF Battle Tower Lobby, Corridor, Elevator, Battle & Multi Rooms BGM (the song the HnS Tower maps actually use) TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_FRONTIER` | Battle Frontier Outside East/West BGM TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_DOME_LOBBY` | Battle Dome Lobby & Corridor BGM TODO: GBS CONVERSION | `gbs_battletowerlobby_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_HALL` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_TOWER` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_TOWER_RECEPTION` | Battle Frontier / hall / lobby / museum / radio ruin loop | `mus_tcg_challengehall_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_UNOWN` | Used by the Radio | `gbs_ruinsofalphradio_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_ARENA` | Battle Arena BGM TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_DOME` | Battle Dome Battle & Pre-Battle Rooms BGM TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_PALACE` | Battle Palace BGM TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_PIKE` | Battle Pike BGM (All Rooms) TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_FACTORY` | Battle Factory BGM (All Rooms) TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_PYRAMID` | Battle Pyramid Lobby & Floor (Script triggered) TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_B_PYRAMID_TOP` | Battle Pyramid Top Floor BGM (Script triggered) TODO: GBS CONVERSION | `gbs_battletowertheme_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_FACTORY` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_ARCADE` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_B_CASTLE` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_TRAINER_TOWER` | Battle Frontier / Trainer Tower facility battle / lobby loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CONTEST` | contest / challenge cup / Bug Catching Contest preparation loop | `mus_tcg_grchallengecup_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CONTEST_LOBBY` | contest / challenge cup / Bug Catching Contest preparation loop | `mus_tcg_grchallengecup_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_BUG_CONTEST_PREP` | BGM once the Bug Catching Contest is started when talking to an Attendant | `gbs_contestresults_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_CONTEST_RESULTS` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LINK_CONTEST_P1` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LINK_CONTEST_P2` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LINK_CONTEST_P3` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_LINK_CONTEST_P4` | contest results / Link Contest loop | `mus_tcg_matchdraw_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_LOBBY` | Trainer Hill Entrance & Elevator | `gbs_hg_pokeathlonlobby_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_START` | Trainer Hill Floor 1 & 2 | `gbs_hg_pokeathlonstart_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_BEFORE` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_EVENT` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_FINALS` | Trainer Hill Floor 3 & 4 | `gbs_hg_pokeathlonfinals_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_RESULTS` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_END` | Pokeathlon / Trainer Hill lobby, ceremony, event and results loop | `mus_tcg_pokemondome_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_POKEATHLON_WINNER` | Pokeathlon / Trainer Hill winner loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| **Events, radio and side areas** | | | |
| `MUS_HG_EUSINE` | BGM during Euisine event in Cianwood City TODO: There are more spots where this can be added. | `gbs_lookmysticalman_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_FOLLOW_ME_1` | Mom's Song (Played when talking to her) | `gbs_mom_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_FOLLOW_ME_2` | BGM during "Follow Me" events in Cherrygrove and Violet City (School) | `gbs_showmearound_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RIVAL_EXIT` | BGM for after Rival Battles | `gbs_aftertherivalfight_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_RIVAL_EXIT` | rival departure / post-battle cue | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_LUGIA_APPEARS` | Lugia cave event loop | `mus_tcg_fort4_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_ROCKET` | BGM during Giovanni scene in Tohjo Falls & When Radio is used during rocket takeover | `gbs_lakeofragerocketradio_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_BUENA` | Used by the Radio (Buena's Password station) | `gbs_buenaspassword_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_ROUTE101` | radio Hoenn/Sinnoh route station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_ROUTE201` | radio Hoenn/Sinnoh route station loop | `mus_tcg_overworld_Header` | `MUSIC_PLAYER_BGM` |
| **Encounter stings** | | | |
| `MUS_RG_ENCOUNTER_GIRL` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_JIGGLYPUFF` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_GIRL_1` | Encounter sting for Trainer Classes: Beauty, CoolTrainer (F), Swimmer (F), Parasol Lady, Young Couple, Battle Girl | `gbs_lookbeauty_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_GIRL` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_FEMALE` | quirky / female trainer encounter jingle | `mus_tcg_imakuniblack_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_GIRL_2` | Kimono Girl / second female encounter jingle | `mus_tcg_imakunired_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_KIMONO_GIRL` | Kimono Girl / second female encounter jingle | `mus_tcg_imakunired_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_BOY` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_BOY_1` | Encounter sting for Trainer Classes: Youngster, Bug Catcher, School Kid, Bird Keeper, Psychic (M), Camper | `gbs_lookyoungster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_MALE` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_RICH` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_HIKER` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_COOL` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_TWINS` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_INTERVIEWER` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_SWIMMER` | ordinary male / hiker / swimmer / interviewer encounter jingle | `mus_tcg_matchstartmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_BOY_2` | second trainer-class encounter jingle | `mus_tcg_matchstartclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_SAGE` | Encounter sting for Trainer Classes: Sage, Hex Maniac, Expert (M), Expert (F) | `gbs_looksage_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_INTENSE` | Sage / Elite Four / Champion encounter jingle | `mus_tcg_matchstartgrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_ELITE_FOUR` | Sage / Elite Four / Champion encounter jingle | `mus_tcg_matchstartgrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_CHAMPION` | Sage / Elite Four / Champion encounter jingle | `mus_tcg_matchstartgrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_SUSPICIOUS_1` | Encounter sting for Trainer Classes: Juggler, Super Nerd, Collector, PokéManiac, Burglar | `gbs_lookpokemaniac_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_SUSPICIOUS_2` | Encounter sting for Trainer Classes: Hiker, Biker, Dragon Tamer, Firebreather, Pokéfan, Fisherman, Sailor, Black Belt, Gentleman, CoolTrainer (M), Guitarist, Swimmer (M) | `gbs_lookhiker_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_DEOXYS` | suspicious figure / Deoxys encounter jingle | `mus_tcg_matchstartgrexecs_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_SUSPICIOUS` | suspicious figure / Deoxys encounter jingle | `mus_tcg_matchstartgrexecs_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_ROCKET` | Encounter sting for Trainer Classes: Team Rocket | `gbs_lookrocket_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_ROCKET` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_INTRO_FIGHT` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_INTRO_BATTLE` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_AQUA` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_MAGMA` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_DP_LEGEND_APPEARS` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RAYQUAZA_APPEARS` | villain / legendary appearance reveal cue | `mus_tcg_herecomesgr_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_GYM_LEADER` | Gym Leader encounter jingle | `mus_tcg_matchstartgrleader_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_ENCOUNTER_RIVAL` | Rival / Brendan / May encounter jingle | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_ENCOUNTER_RIVAL` | Encounter sting for Rival battles | `gbs_lookrival_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_BRENDAN` | Rival / Brendan / May encounter jingle | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_ENCOUNTER_MAY` | Rival / Brendan / May encounter jingle | `mus_tcg_ronald_Header` | `MUSIC_PLAYER_BGM` |
| **Wild, trainer, leader, rival and boss battles** | | | |
| `MUS_HG_VS_WILD` | BGM during wild battles in Johto | `gbs_johtowildbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_WILD` | Johto / standard wild battle loop | `mus_tcg_duelthemeclubmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_WILD` | Johto / standard wild battle loop | `mus_tcg_duelthemeclubmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_WILD_KANTO` | Kanto / Alola post-game wild battle loop | `mus_tcg_duelthemegrmember_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_TRAINER` | BGM during battles with Johto trainers | `gbs_johtotrainerbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_TRAINER_KANTO` | BGM during battles with Kanto trainers | `gbs_kantotrainerbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_TRAINER` | BGM during Battle Frontier & link battles TODO: GBS CONVERSION | `gbs_johtotrainerbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_TRAINER` | Johto / Kanto / link trainer battle loop and Trainer radio | `mus_tcg_duelthemeclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_RADIO_TRAINER` | Johto / Kanto / link trainer battle loop and Trainer radio | `mus_tcg_duelthemeclubmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_GYM_LEADER` | BGM during battles with Johto Gym Leaders & Elite Four members | `gbs_johtogymbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_GYM_LEADER_KANTO` | BGM during battles with Kanto Gym Leaders | `gbs_kantogymbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_RIVAL` | BGM during battles with the player's Rival | `gbs_rivalbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_GYM_LEADER` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_GYM_LEADER` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_RIVAL` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_ELITE_FOUR` | Gym Leader / Elite Four / Rival duel loop | `mus_tcg_duelthemegrandmaster_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_ROCKET` | BGM during battles with Team Rocket members | `gbs_rocketbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_AQUA_MAGMA` | Team Rocket / villain boss duel loop | `mus_tcg_duelthemegrleader_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_AQUA_MAGMA_LEADER` | Team Rocket / villain boss duel loop | `mus_tcg_duelthemegrleader_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_CHAMPION` | BGM during battles with Champion Lance & Red (TRAINER_CLASS_CHAMPION & TRAINER_CLASS_PKMN_TRAINER_1) | `gbs_championbattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_CHAMPION` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_CHAMPION` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_FRONTIER_BRAIN` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_FRONTIER_BRAIN` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_SUICUNE` | BGM during static Suicune encounter | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_ENTEI` | BGM during static/roaming Entei encounter (same as Suicune's Music) | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_RAIKOU` | BGM during static/roaming Raikou encounter (same as Suicune's Music) | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_HO_OH` | BGM during static Ho-oh encounter  TODO: GBS CONVERSION | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_LUGIA` | BGM during static Lugia encounter TODO: GBS CONVERSION | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_KYOGRE_GROUDON` | BGM for static encounter with Rayquaza  TODO: GBS CONVERSION | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VS_ARCEUS` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_KYOGRE_GROUDON` | Wild (not static) encounters with Kyogre and Groudon TODO: GBS CONVERSION | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_REGI` | Wild and static encounters with Regi Pokémon TODO: GBS CONVERSION | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_MEW` | BGM for static Mew Encounter TODO: GBS CONVERSION | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VS_RAYQUAZA` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_DEOXYS` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_MEWTWO` | BGM for Static Mewtwo Encounter TODO: GBS CONVERSION | `gbs_suicunebattle_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VS_LEGEND` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_C_VS_LEGEND_BEAST` | Champion / Frontier Brain / legendary / boss duel loop | `mus_tcg_duelthemegrking_Header` | `MUSIC_PLAYER_BGM` |
| **Victory music** | | | |
| `MUS_VICTORY_WILD` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_WILD` | BGM when winning a wild Pokémon battle | `gbs_wildpokemonvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VICTORY_WILD` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_TRAINER` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_TRAINER` | BGM when winning a trainer battle | `gbs_trainervictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VICTORY_TRAINER` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_AQUA_MAGMA` | wild / trainer / villain victory loop | `mus_tcg_matchvictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_GYM_LEADER` | Gym Leader / Elite Four / Champion / Frontier Brain major victory | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_GYM_LEADER` | BGM when winning a battle with Gym Leaders, Elite Four, and Champion | `gbs_gymleadervictory_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_VICTORY_GYM_LEADER` | Gym Leader / Elite Four / Champion / Frontier Brain major victory | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_VICTORY_LEAGUE` | Gym Leader / Elite Four / Champion / Frontier Brain major victory | `mus_tcg_grandmastercupchampion_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_VICTORY_FRONTIER_BRAIN` | BGM when winning a battle with a Frontier Brain | `gbs_gymleadervictory_Header` | `MUSIC_PLAYER_BGM` |
| **Evolution, Game Corner and miscellaneous loops** | | | |
| `MUS_EVOLUTION` | Evolution/Hatching/Trading BGM | `gbs_evolution_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_EVOLUTION` | evolution / hatching background loop (TCG fanfare2 substitute) | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_EVOLUTION_NO_INTRO` | evolution / hatching background loop (TCG fanfare2 substitute) | `mus_tcg_fanfare2_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_GAME_CORNER` | Game Corner floor loop | `mus_tcg_gamecenter_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_RG_GAME_CORNER` | Game Corner floor loop | `mus_tcg_gamecenter_Header` | `MUSIC_PLAYER_BGM` |
| `MUS_HG_GAME_CORNER` | Goldenrod Game Corner BGM & Celadon Game Corner BGM | `gbs_gamecorner_Header` | `MUSIC_PLAYER_BGM` |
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
| `MUS_SAFARI_ZONE` | Fuchsia City Safari Zone TODO: Change to HG Variant? | `gbs_hg_safarizone_Header` | `MUSIC_PLAYER_BGM` |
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
