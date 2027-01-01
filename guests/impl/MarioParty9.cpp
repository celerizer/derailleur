#include "MarioParty9.h"
#include "DrNetplay.h"
#include "DrRandom.h"
#include "DrPaths.h"

#include <QRetro.h>

static const dr_value_t MP9_MINIGAME_TO_LOAD = { 0x816FF828, DR_VALUE_TYPE_S32 };

static const dr_value_t MP9_RNG = { 0x8026E390, DR_VALUE_TYPE_U32 };
static const dr_value_t MP9_TIMER = { 0x8026E2AC, DR_VALUE_TYPE_U32 };

static const size_t MP9_NUM_PLAYERS_ADDR = 0x81752534;

/// bool - Whether or not this player is a bot
static const dr_value_t MP9_IS_BOT[4] = {
  { 0x81752548, DR_VALUE_TYPE_U8 },
  { 0x81752570, DR_VALUE_TYPE_U8 },
  { 0x81752598, DR_VALUE_TYPE_U8 },
  { 0x817525C0, DR_VALUE_TYPE_U8 }
};

/// s32 - Mini-game team. In a 1v3 the group is 1 and the solo is 0 (matches other MPs).
static const dr_value_t MP9_TEAM[4] = {
  { 0x8175254C, DR_VALUE_TYPE_S32 },
  { 0x81752574, DR_VALUE_TYPE_S32 },
  { 0x8175259C, DR_VALUE_TYPE_S32 },
  { 0x817525C4, DR_VALUE_TYPE_S32 }
};

/// s32
static const dr_value_t MP9_CPU_DIFFICULTY[4] = {
  { 0x81752550, DR_VALUE_TYPE_S32 },
  { 0x81752578, DR_VALUE_TYPE_S32 },
  { 0x817525A0, DR_VALUE_TYPE_S32 },
  { 0x817525C8, DR_VALUE_TYPE_S32 }
};

/// s32
static const dr_value_t MP9_CHARACTER[4] = {
  { 0x81752554, DR_VALUE_TYPE_S32 },
  { 0x8175257C, DR_VALUE_TYPE_S32 },
  { 0x817525A4, DR_VALUE_TYPE_S32 },
  { 0x817525CC, DR_VALUE_TYPE_S32 }
};

/// s32 - The results placement after the mini-game. 0=1st, 1=2nd, 2=3rd, 3=4th
static const dr_value_t MP9_RESULT_PLACEMENT[4] = {
  { 0x81752558, DR_VALUE_TYPE_S32 },
  { 0x81752580, DR_VALUE_TYPE_S32 },
  { 0x817525A8, DR_VALUE_TYPE_S32 },
  { 0x817525D0, DR_VALUE_TYPE_S32 }
};

/// s32 - The number of mini-stars obtained from the mini-game
static const size_t MP9_RESULT_AWARD_ADDR[4] = { 0x81752560, 0x81752588, 0x817525B0, 0x817525D8 };

/// s32 - The number of mini-stars the player has
static const size_t MP9_MINI_STARS_ADDR[4] = { 0x81752568, 0x81752590, 0x817525B8, 0x817525E0 };

/// u32 - total party points; when this increases the mini-game has finished
static const dr_value_t MP9_PARTY_POINTS = { 0x81752240, DR_VALUE_TYPE_U32 };

/// s32 - -1 until the mini-game actually starts. Controls stay on the pointer
/// while this reads -1, then switch to the mini-game's own layout.
static const dr_value_t MP9_MINIGAME_STARTED = { 0x81752520, DR_VALUE_TYPE_S32 };

/// OSModuleInfo list head; each node is { id, next, ... } with the section table pointer at +0x10.
static const dr_value_t MP9_OS_MODULE_LIST_HEAD = { 0x800030C8, DR_VALUE_TYPE_POINTER };
static const unsigned MP9_MODULE_LIST_MAX = 32;
/// OSModuleInfo: pointer - section table ({ addr | exec bit, size }); .data is section 5, .bss 6
static const size_t MP9_MODULE_SECTION_INFO = 0x10;
static const unsigned MP9_MODULE_SECTION_DATA = 5;
static const unsigned MP9_MODULE_SECTION_BSS = 6;

/// The explanation screen (inst.rel). Its scene decides once, in its constructor, whether to
/// offer "back" (freeplay only), then reads that byte every frame for both the B button and
/// the back layout. The constructor runs as the module links, so patching the code races it;
/// clearing the byte doesn't.
static const unsigned MP9_INST_MODULE_ID = 0xF;
/// inst .bss+0x50 holds the scene pointer
static const size_t MP9_INST_SCENE_PTR_BSS_OFFSET = 0x50;
/// The scene's vtable, inst .data+0x9F4; checked so we never write through a stale pointer
static const size_t MP9_INST_SCENE_VTABLE_DATA_OFFSET = 0x9F4;
/// u8 - nonzero when the back option is enabled
static const size_t MP9_INST_SCENE_BACK_ENABLED_OFFSET = 0x118;

/// u32 - partner index in Bowser Jr. mini-games. Unused for now; noted here in case we ever support those.
static const size_t MP9_BOWSER_JR_PARTNER_ADDR = 0x8175261C;

/* MP9's playable roster, in native id order. */
typedef enum
{
  MP9_CHARACTER_MARIO = 0x0,
  MP9_CHARACTER_LUIGI = 0x1,
  MP9_CHARACTER_PEACH = 0x2,
  MP9_CHARACTER_DAISY = 0x3,
  MP9_CHARACTER_WARIO = 0x4,
  MP9_CHARACTER_WALUIGI = 0x5,
  MP9_CHARACTER_YOSHI = 0x6,
  MP9_CHARACTER_BIRDO = 0x7,
  MP9_CHARACTER_TOAD = 0x8,
  MP9_CHARACTER_KOOPA_TROOPA = 0x9,
  MP9_CHARACTER_SHY_GUY = 0xA,
  MP9_CHARACTER_KAMEK = 0xB
} mp9_character;

/// How many characters MP9's roster holds, numbered from 0 (see mp9_character).
static const unsigned MP9_ROSTER_SIZE = 12;

static dr_character_id_t mp9_char_from_dr(dr_character character)
{
  switch (character)
  {
  /* Supported characters */
  case DR_CHARACTER_MARIO:
    return { MP9_CHARACTER_MARIO, true };
  case DR_CHARACTER_LUIGI:
    return { MP9_CHARACTER_LUIGI, true };
  case DR_CHARACTER_PEACH:
    return { MP9_CHARACTER_PEACH, true };
  case DR_CHARACTER_DAISY:
    return { MP9_CHARACTER_DAISY, true };
  case DR_CHARACTER_WARIO:
    return { MP9_CHARACTER_WARIO, true };
  case DR_CHARACTER_WALUIGI:
    return { MP9_CHARACTER_WALUIGI, true };
  case DR_CHARACTER_YOSHI:
    return { MP9_CHARACTER_YOSHI, true };
  case DR_CHARACTER_BIRDO:
    return { MP9_CHARACTER_BIRDO, true };
  case DR_CHARACTER_TOAD:
    return { MP9_CHARACTER_TOAD, true };

  /* Character replacements */
  case DR_CHARACTER_DONKEY_KONG:
    return { MP9_CHARACTER_KAMEK, false };
  case DR_CHARACTER_BOO:
    return { MP9_CHARACTER_SHY_GUY, false };
  case DR_CHARACTER_KOOPA_KID:
    return { MP9_CHARACTER_WARIO, false };
  case DR_CHARACTER_KOOPA_KID_R:
    return { MP9_CHARACTER_MARIO, false };
  case DR_CHARACTER_KOOPA_KID_G:
    return { MP9_CHARACTER_LUIGI, false };
  case DR_CHARACTER_KOOPA_KID_B:
    return { MP9_CHARACTER_WARIO, false };
  case DR_CHARACTER_TOADETTE:
    return { MP9_CHARACTER_PEACH, false };
  case DR_CHARACTER_DRY_BONES:
    return { MP9_CHARACTER_KOOPA_TROOPA, false };
  case DR_CHARACTER_BLOOPER:
    return { MP9_CHARACTER_PEACH, false };
  case DR_CHARACTER_HAMMER_BRO:
    return { MP9_CHARACTER_MARIO, false };
  default:
    return { MP9_CHARACTER_MARIO, false };
  }
}

static int32_t mp9Difficulty(dr_difficulty d)
{
  switch (d)
  {
  case DR_DIFFICULTY_VERY_EASY:
    return 0;
  case DR_DIFFICULTY_EASY:
    return 1;
  case DR_DIFFICULTY_NORMAL:
    return 2;
  case DR_DIFFICULTY_HARD:
    return 3;
  case DR_DIFFICULTY_VERY_HARD:
    return 4;
  default:
    return 2;
  }
}

static const dr_mp_minigame_t MP9_MINIGAMES[] =
{
  { "Ruins Rumble", DR_MINIGAME_1V3, 0x00, 0, DR_WII_CONTROL_SPLIT(DR_WII_CONTROL_SIDEWAYS_MOTION, DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Hazard Hold", DR_MINIGAME_1V3, 0x01, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Line in the Sand", DR_MINIGAME_1V3, 0x02, 0, { DR_QUIRK_BITS_EFB_TO_TEXTURE | DR_WII_CONTROL_SPLIT_BITS(DR_WII_CONTROL_POINTER, DR_WII_CONTROL_SIDEWAYS_BUTTONS) }, DR_FLAG_NO_NETPLAY },
  { "Block and Roll", DR_MINIGAME_1V3, 0x03, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Tackle Takedown", DR_MINIGAME_1V3, 0x04, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Weird Wheels", DR_MINIGAME_1V3, 0x05, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Spike-n-Span", DR_MINIGAME_1V3, 0x06, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Hole Hogs", DR_MINIGAME_1V3, 0x07, 0, { DR_QUIRK_BITS_SAFE_TEXTURE_CACHE | DR_WII_CONTROL_SPLIT_BITS(DR_WII_CONTROL_POINTER, DR_WII_CONTROL_SIDEWAYS_BUTTONS) }, DR_FLAG_NO_NETPLAY },
  { "Pix Fix", DR_MINIGAME_1V3, 0x08, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Mob Sleds", DR_MINIGAME_1V3, 0x09, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },

  { "Mecha March", DR_MINIGAME_PAIR, 0x0A, 0, DR_WII_CONTROL(DR_WII_CONTROL_WAGGLE), DR_NO_FLAGS },
  { "Bowser Pop", DR_MINIGAME_PAIR, 0x0B, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Double Pounder", DR_MINIGAME_PAIR, 0x0C, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Zoom Room", DR_MINIGAME_PAIR, 0x0D, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Cage Match", DR_MINIGAME_PAIR, 0x0E, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Crossfire Caverns", DR_MINIGAME_PAIR, 0x0F, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Bumper Sparks", DR_MINIGAME_PAIR, 0x10, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Sand Trap", DR_MINIGAME_PAIR, 0x11, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Pair of Aces", DR_MINIGAME_PAIR, 0x12, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Pedal to the Paddle", DR_MINIGAME_PAIR, 0x13, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },

  { "Urn It", DR_MINIGAME_4P, 0x14, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Billistics", DR_MINIGAME_4P, 0x15, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Snow Go", DR_MINIGAME_4P, 0x16, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Skyjinks", DR_MINIGAME_4P, 0x17, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Player Conveyor", DR_MINIGAME_4P, 0x18, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Fungi Frenzy", DR_MINIGAME_4P, 0x19, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Jigsaw Jumble", DR_MINIGAME_4P, 0x1A, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Twist Ending", DR_MINIGAME_4P, 0x1B, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Peak Precision", DR_MINIGAME_4P, 0x1C, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Speeding Bullets", DR_MINIGAME_4P, 0x1D, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Launch Break", DR_MINIGAME_4P, 0x1E, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Polar Extreme", DR_MINIGAME_4P, 0x1F, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Logger Heads", DR_MINIGAME_4P, 0x20, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Smash Compactor", DR_MINIGAME_4P, 0x21, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Goomba Bowling", DR_MINIGAME_4P, 0x22, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Pianta Pool", DR_MINIGAME_4P, 0x23, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Bumper Bubbles", DR_MINIGAME_4P, 0x24, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Buddy Bounce", DR_MINIGAME_4P, 0x25, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Pizza Me, Mario", DR_MINIGAME_4P, 0x26, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Chain Event", DR_MINIGAME_4P, 0x27, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Pit or Platter", DR_MINIGAME_4P, 0x28, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Skipping Class", DR_MINIGAME_4P, 0x29, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Flinger Painting", DR_MINIGAME_4P, 0x2A, 0, { DR_QUIRK_BITS_EFB_TO_TEXTURE | DR_WII_CONTROL_BITS(DR_WII_CONTROL_POINTER) }, DR_FLAG_NO_NETPLAY },
  { "Goomba Spotting", DR_MINIGAME_4P, 0x2B, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Thwomper Room", DR_MINIGAME_4P, 0x2C, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Ballistic Beach", DR_MINIGAME_4P, 0x2D, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Plunder Ground", DR_MINIGAME_4P, 0x2E, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Tumble Temple", DR_MINIGAME_4P, 0x2F, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Tuber Tug", DR_MINIGAME_4P, 0x30, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// sucks
  { "Piranha Patch", DR_MINIGAME_4P, 0x31, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Upward Mobility", DR_MINIGAME_4P, 0x32, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Manor of Escape", DR_MINIGAME_4P, 0x33, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Toad and Go Seek", DR_MINIGAME_4P, 0x34, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Goomba Village", DR_MINIGAME_4P, 0x35, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Growing Up", DR_MINIGAME_4P, 0x36, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Card Smarts", DR_MINIGAME_4P, 0x37, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Bomb Barge", DR_MINIGAME_4P, 0x38, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Ring Leader", DR_MINIGAME_4P, 0x39, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Magma Mayhem", DR_MINIGAME_4P, 0x3A, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Don't Look - todo controls", DR_MINIGAME_INVALID, 0x3B, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Pinball Fall", DR_MINIGAME_4P, 0x3C, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Pier Pressure", DR_MINIGAME_4P, 0x3D, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "10 to Win", DR_MINIGAME_4P, 0x3E, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Mecha Choice", DR_MINIGAME_4P, 0x3F, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },

  { "Castle Clearout", DR_MINIGAME_SPECIAL, 0x40, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },

  // 0x41 Bowser Jr. Breakdown -- duplicate id; use 0x47 instead
  { "Sock It to Lakitu", DR_MINIGAME_BATTLE, 0x42, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Whomp Stomp", DR_MINIGAME_BATTLE, 0x43, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Deck Dry Bones", DR_MINIGAME_BATTLE, 0x44, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Cheep Cheep Shot", DR_MINIGAME_BATTLE, 0x45, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Spike Strike", DR_MINIGAME_BATTLE, 0x46, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Bowser Jr. Breakdown", DR_MINIGAME_BATTLE, 0x47, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Diddy's Banana Blast", DR_MINIGAME_4P, 0x48, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Wiggler Bounce", DR_MINIGAME_BATTLE, 0x49, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Bombard King Bob-omb", DR_MINIGAME_BATTLE, 0x4A, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "King Boo's Puzzle Attack", DR_MINIGAME_BATTLE, 0x4B, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Blooper Barrage", DR_MINIGAME_BATTLE, 0x4C, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Chain Chomp Romp", DR_MINIGAME_BATTLE, 0x4D, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "Bowser's Block Battle", DR_MINIGAME_BATTLE, 0x4E, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },
  { "DK's Banana Bonus", DR_MINIGAME_4P, 0x4F, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS },

  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0, DR_NO_QUIRKS, DR_NO_FLAGS },
};

MarioParty9::MarioParty9(QObject *parent)
  : DrGuestWii("wii-mp9", (DrPaths::instance().romsDirectory() + "/Mario Party 9 (USA, Asia) (En,Fr,Es)").toStdString(), parent)
{
}

size_t MarioParty9::moduleAddress(unsigned module_id)
{
  int64_t node = 0;
  unsigned i;

  if (m_retro->readValue(&node, MP9_OS_MODULE_LIST_HEAD) != DR_OK)
    return 0;

  for (i = 0; i < MP9_MODULE_LIST_MAX && node; i++)
  {
    int64_t id = 0;

    if (m_retro->readValue(&id, { static_cast<size_t>(node), DR_VALUE_TYPE_U32 }) != DR_OK)
      return 0;
    if (id == static_cast<int64_t>(module_id))
      return static_cast<size_t>(node);
    if (m_retro->readValue(&node, { static_cast<size_t>(node) + 4, DR_VALUE_TYPE_POINTER }) != DR_OK)
      return 0;
  }

  return 0;
}

void MarioParty9::disableBackButton()
{
  const size_t module = moduleAddress(MP9_INST_MODULE_ID);
  int64_t sections = 0, data = 0, bss = 0, scene = 0, vtable = 0;

  if (!module)
    return;

  /* Linked section offsets are absolute; bit 0 is the executable flag */
  if (m_retro->readValue(&sections, { module + MP9_MODULE_SECTION_INFO, DR_VALUE_TYPE_POINTER }) != DR_OK ||
      m_retro->readValue(&data,
        { static_cast<size_t>(sections) + MP9_MODULE_SECTION_DATA * 8, DR_VALUE_TYPE_U32 }) != DR_OK ||
      m_retro->readValue(&bss,
        { static_cast<size_t>(sections) + MP9_MODULE_SECTION_BSS * 8, DR_VALUE_TYPE_U32 }) != DR_OK)
    return;
  data &= ~1;
  bss &= ~1;

  if (m_retro->readValue(&scene,
        { static_cast<size_t>(bss) + MP9_INST_SCENE_PTR_BSS_OFFSET, DR_VALUE_TYPE_POINTER }) != DR_OK ||
      !scene ||
      m_retro->readValue(&vtable, { static_cast<size_t>(scene), DR_VALUE_TYPE_U32 }) != DR_OK ||
      vtable != data + static_cast<int64_t>(MP9_INST_SCENE_VTABLE_DATA_OFFSET))
    return;

  m_retro->writeValue(0,
    { static_cast<size_t>(scene) + MP9_INST_SCENE_BACK_ENABLED_OFFSET, DR_VALUE_TYPE_U8 });
}

void MarioParty9::onFrame()
{
  disableBackButton();

  if (!m_minigameActive)
  {
    if (++m_minigameFrames >= 48)
    {
      m_minigameFrames = 0;
      start();
    }
    return;
  }

  m_minigameFrames++;

  /* Use pointer control until start is pressed */
  if (!m_controlsApplied && m_minigame && m_minigameFrames >= 60)
  {
    int64_t started = -1;
    if (m_retro->readValue(&started, MP9_MINIGAME_STARTED) == DR_OK && started != -1)
    {
      applyControlRemap(m_minigame->quirks, m_players);
      m_controlsApplied = true;
      if (DrNetplay::sessionActive())
        m_resyncCountdown = 120;
    }
  }

  /* Resync peers */
  if (m_resyncCountdown > 0 && --m_resyncCountdown == 0 && DrNetplay::sessionServer())
    emit hardResync();

  if (!m_finishScheduled)
  {
    int64_t points = 0;
    if (m_retro->readValue(&points, MP9_PARTY_POINTS) == DR_OK &&
        points > m_partyPointsStart)
    {
      m_finishScheduled = true;
      finish(150);
    }
  }
}

const dr_mp_minigame_t *MarioParty9::minigames() const
{
  return MP9_MINIGAMES;
}

void MarioParty9::onLoad(const DrGameData &data)
{
  unsigned characters[4] = { 0, 0, 0, 0 };

  m_retro->loadState(state());

  m_minigameFrames = 0;
  m_finishScheduled = false;
  m_resyncCountdown = 0;

  m_partyPointsStart = 0;
  m_retro->readValue(&m_partyPointsStart, MP9_PARTY_POINTS);

  m_retro->writeValue(data.minigame->minigame_id, MP9_MINIGAME_TO_LOAD);

  /* Re-seed RNG as it does not update every frame */
  const uint32_t seed = static_cast<uint32_t>(DrRandom::instance().next());
  m_retro->writeValue(seed, MP9_RNG);
  log(DR_LOG_INFO, qPrintable(QString("RNG seed: 0x%1").arg(seed, 8, 16, QChar('0'))));

  /* Anyone MP9 doesn't have takes a free slot rather than doubling up on whoever
   * their stand-in points at. */
  dr_resolve_characters(mp9_char_from_dr, m_players, MP9_ROSTER_SIZE, characters);

  for (unsigned i = 0; i < 4; i++)
  {
    const unsigned slot = m_players[i].control_port;

    m_retro->writeValue(static_cast<int32_t>(characters[i]), MP9_CHARACTER[slot]);

    int32_t diff = mp9Difficulty(m_players[i].difficulty);
    m_retro->writeValue(diff, MP9_CPU_DIFFICULTY[slot]);

    uint8_t bot = m_players[i].control_type == DR_CONTROL_TYPE_CPU ? 1 : 0;
    m_retro->writeValue(bot, MP9_IS_BOT[slot]);

    /* Set "1-vs.-Rivals" teams -- use a continuous write because free play overwrites it */
    int32_t team = m_players[i].team_type == DR_TEAM_TYPE_1V3_GROUP ? 1 : 0;
    m_retro->writeValueForFrames(team, MP9_TEAM[slot], 60);
  }

  /* The start button is clicked with the pointer; onFrame() swaps to the mini-game's
   * own layout once MP9_MINIGAME_STARTED leaves -1. */
  m_controlsApplied = false;
  applyControlProfile(DR_WII_CONTROL_POINTER);
}

dr_sync_validator_t MarioParty9::syncValidator(void)
{
  dr_sync_validator_t sync = { 0, 0 };
  int64_t value = 0;

  if (m_retro->readValue(&value, MP9_RNG) == DR_OK)
    sync.rng = static_cast<uint32_t>(value);
  if (m_retro->readValue(&value, MP9_TIMER) == DR_OK)
    sync.timer = static_cast<uint32_t>(value);
  return sync;
}

dr_minigame_result_t MarioParty9::result(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };
  if (index >= 4)
    return result;

  const unsigned slot = m_players[index].control_port;

  int64_t place = -1;
  if (m_retro->readValue(&place, MP9_RESULT_PLACEMENT[slot]) != DR_OK)
    return result;

  const dr_minigame_type type = m_minigame ? m_minigame->type : DR_MINIGAME_4P;

  /**
   * 4P: 0 is the winner(s)
   * 1-vs.-Rivals: 1 is the winner(s)
   * Battle: Ordered by placement
   */

  if (type == DR_MINIGAME_BATTLE)
    result.coins = place;
  else if (place == (type == DR_MINIGAME_1V3 ? 1 : 0))
    result.coins = 10;

  return result;
}
