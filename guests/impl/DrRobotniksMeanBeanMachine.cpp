#include "DrRobotniksMeanBeanMachine.h"
#include "DrRandom.h"
#include <QString>
#include <QRetro.h>

// u8 1P Vs. 2P menu selections
static const dr_value_t DRMBM_LEVELINDEX[2] = {
  { 0xE1E6, DR_VALUE_TYPE_U8 },
  { 0xE366, DR_VALUE_TYPE_U8 }
};

// u8 Level Selection State
static const dr_value_t DRMBM_SELECTSTATE = { 0xE1E9, DR_VALUE_TYPE_U8 };

static const dr_value_t DRMBM_SELECT[2] = {
  { 0xE1C4, DR_VALUE_TYPE_U16 },
  { 0xE344, DR_VALUE_TYPE_U16 }
};

// u8 Bot
static const dr_value_t DRMBM_COM = { 0x1959, DR_VALUE_TYPE_U8 };

//u8 changes how CPU's play based on the characters in the game
static const dr_value_t DRMBM_COM_STYLE = { 0x112, DR_VALUE_TYPE_U8 };

// u8 Timers
static const dr_value_t DRMBM_TIMER[2] = {
  { 0xE1E8, DR_VALUE_TYPE_U16 },
  { 0xE368, DR_VALUE_TYPE_U16 },
};

// u8 State
static const dr_value_t DRMBM_STATE = {0xA5B, DR_VALUE_TYPE_U8};

// u8 Results screen
static const dr_value_t DRMBM_RESULTS = {0xA54, DR_VALUE_TYPE_U8};

// u8 Scores
static const dr_value_t DRMBM_WINS[2] = {
  {0x129, DR_VALUE_TYPE_U8},
  {0x128, DR_VALUE_TYPE_U8}
};

// u8 Restart match
static const dr_value_t DRMBM_RESTART = {0xA3A, DR_VALUE_TYPE_U8};

// u8 End Match Screen
static const dr_value_t DRMBM_ENDSCREEN = {0xA3B, DR_VALUE_TYPE_U8};

// u16 RNG seed
static const dr_value_t DRMBM_SEED = {0x1116, DR_VALUE_TYPE_U16};

/* Goes over from 0xFED40 to 0xFED6A (ex. 50,52,54 & 5A,5C,5E) to build the data load for 1P and 2P along with the "NEXT" sprite */
static const char DRMBM_PATCH_BUILDER[] = {
  "0FED40:0003"
  "+0FED42:C124"
  "+0FED44:C500"
  "+0FED46:301E"
  "+0FED48:443C"
  "+0FED4A:FF00"
  "+0FED4C:C21C"
  "+0FED4E:8500"
  "+0FED56:C22A"
  "+0FED58:A500"
  "+0FED60:CA20"
  "+0FED62:C500"
  "+0FED64:3A1A"
  "+0FED66:3238"
  "+0FED68:1EFF"
  "+0FED6A:00FF",
};

static const dr_mp_minigame_t DRROBOTNIKSMEANBEANMACHINE_MINIGAMES[] = {
  { "Mean Bean: 2 Wins (Easiest)", DR_MINIGAME_DUEL, 0x00, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Mean Bean: 2 Wins (Easy)", DR_MINIGAME_DUEL, 0x01, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Mean Bean: 2 Wins (Normal)", DR_MINIGAME_DUEL, 0x02, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Mean Bean: 2 Wins (Hard)", DR_MINIGAME_DUEL, 0x03, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Mean Bean: 2 Wins (Hardest)", DR_MINIGAME_DUEL, 0x04, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Mean Bean: 2 Wins (Random)", DR_MINIGAME_DUEL, 0x05, 0xEE, DR_NO_QUIRKS, DR_NO_FLAGS },
  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
};

DrRobotniksMeanBeanMachine::DrRobotniksMeanBeanMachine(QObject *parent)
  : DrGuestMD(parent)
{
  m_retro->init(coreId(), rom());
}


const dr_mp_minigame_t *DrRobotniksMeanBeanMachine::minigames(void) const
{
  return DRROBOTNIKSMEANBEANMACHINE_MINIGAMES;
}


void DrRobotniksMeanBeanMachine::onPrepare(const DrGameData &data) {}

void DrRobotniksMeanBeanMachine::onLoad(const DrGameData &data)
{
  m_difficultyApplied = false;

  m_retro->loadState(state());
  core()->cheatReset();

  /* Build the data load on 0xFED40 */
  core()->cheatSet(0, true, DRMBM_PATCH_BUILDER);

  /* Change the pointer in 0x19CDA point to 0x0FED40 */
  core()->cheatSet(1, true, "019CDA:000F+019CDC:ED40");

  /* Write a random shared seed into the game's seed table */
  const uint16_t seed = static_cast<uint16_t>(DrRandom::instance().next() % 0xFFFF);
  m_retro->writeValue(seed, DRMBM_SEED);

  unsigned slot = 0;
  unsigned bots = 2;

  m_slotToIndex[0] = m_slotToIndex[1] = -1;
  core()->input()->clearPortRoutes();
  for (unsigned i = 0; i < 4 && slot < 2; i++)
  {
    if (m_players[i].team_type == DR_TEAM_TYPE_NONPARTICIPANT)
      continue;

    if (m_players[i].control_type == DR_CONTROL_TYPE_CPU) {

      /* Sadly this game only relies on 1 CPU.
       * there is a DEMO CPU when you wait on the title screen, but I doubt it uses the same one from Scenario Mode,
       * meaning there's no dynamic difficulty set for CPU v.s CPU, so it will just get the last one from the slot. */

      switch (m_players[i].difficulty) {
      case DR_DIFFICULTY_VERY_EASY: // ARMS
        m_cpuBehaviour = 0x03;
        break;
      case DR_DIFFICULTY_EASY: // HUMPTY
        m_cpuBehaviour = 0x0E;
        break;
      case DR_DIFFICULTY_HARD: // SPIKE
        m_cpuBehaviour = 0x08;
        break;
      case DR_DIFFICULTY_VERY_HARD: // SCRATCH
        m_cpuBehaviour = 0x0B;
        break;
      default: // NORMAL & SKWEEL
        m_cpuBehaviour = 0x0F;
        break;
      }
      bots--;
    }

    /* Build patch code for the game to use as character names in the 1P and 2P slot */
    QString code = "";

    /// ALPHABET REFERENCE:
    // 0x80-0xB2 "A" - "Z"
    // Make sure to increment by 2, otherwise It will look like it's sawed in half

    // Those with short names can have their strings end prematurely by putting 0xFF.

    switch (m_players[i].character)
    {
    case DR_CHARACTER_MARIO: // MARIO
      code = ":9880+:A290+:9CFF";
      break;
    case DR_CHARACTER_LUIGI: // LUIGI
      code = ":96A8+:908C+:90FF";
      break;
    case DR_CHARACTER_PEACH: // PEACH
      code = ":9E88+:8084+:8EFF";
      break;
    case DR_CHARACTER_YOSHI: // YOSHI
      code = ":B09C+:A48E+:90FF";
      break;
    case DR_CHARACTER_WARIO: // WARIO
      code = ":AC80+:A290+:9CFF";
      break;
    case DR_CHARACTER_DONKEY_KONG: // DK
      code = ":0086+:9400+:FF00";
      break;
    case DR_CHARACTER_WALUIGI: // WALUI
      code = ":AC80+:96A8+:90FF";
      break;
    case DR_CHARACTER_DAISY: // DAISY
      code = ":8680+:90A4+:B0FF";
      break;
    case DR_CHARACTER_TOAD: // TOAD
      code = ":A69C+:8086+:FF00";
      break;
    case DR_CHARACTER_TOADETTE: // TODET
      code = ":A69C+:8688+:A6FF";
      break;
    case DR_CHARACTER_KOOPA_KID: // K KID
      code = ":9400+:9490+:86FF";
      break;
    case DR_CHARACTER_BOO: // BOO
      code = ":0082+:9C9C+:FF00";
      break;
    case DR_CHARACTER_BIRDO: // BIRDO
      code = ":8290+:A286+:9CFF";
      break;
    case DR_CHARACTER_DRY_BONES: // DRY B
      code = ":86A2+:B000+:82FF";
      break;
    case DR_CHARACTER_KOOPA_KID_R: // RED K
      code = ":A288+:8600+:94FF";
      break;
    case DR_CHARACTER_KOOPA_KID_G: // GRN K
      code = ":8CA2+:9A00+:94FF";
      break;
    case DR_CHARACTER_KOOPA_KID_B: // BLU K (TF2 reference)
      code = ":8296+:A800+:94FF";
      break;
    case DR_CHARACTER_BLOOPER: // BLOOP
      code = ":8296+:9C9C+:9EFF";
      break;
    case DR_CHARACTER_HAMMER_BRO: // H BRO
      code = ":8E00+:82A2+:9CFF";
      break;
    }

    if (code.isEmpty()) {
      code = ":9880+:A290+:9CFF";
      break;
    }

    int32_t PLAYER_STRADR[2] = {0x0FED50, 0x0FED5A};

    code.prepend(QString::number(PLAYER_STRADR[slot], 16).rightJustified(6, '0'));
    code.insert(code.indexOf("+")+1, QString::number(PLAYER_STRADR[slot]+2, 16).rightJustified(6, '0'));
    code.insert(code.indexOf("+", code.indexOf("+") + 1)+1, QString::number(PLAYER_STRADR[slot]+4, 16).rightJustified(6, '0'));

    code = code.toUpper();

    core()->cheatSet(2+slot, true, code.toLocal8Bit());

    /* If the CPU happens to be gotten first in the loop put them in the second slot.
     The game doesn't handle Player 1 as CPU, only Player 2. */

    if (slot == 0 && m_players[i].control_port == DR_CONTROL_TYPE_CPU) {
      m_slotToIndex[1] = static_cast<int>(i);
      core()->input()->setPortRoute(1, static_cast<int>(m_players[i].control_port));
      slot++;
      continue;
    }

    if (m_slotToIndex[1] > -1) {
      m_slotToIndex[0] = static_cast<int>(i);
      core()->input()->setPortRoute(0, static_cast<int>(m_players[i].control_port));
      break;
    }

    m_slotToIndex[slot] = static_cast<int>(i);
    core()->input()->setPortRoute(slot, static_cast<int>(m_players[i].control_port));

    slot++;
  }

  m_retro->writeValue(bots, DRMBM_COM);
}

void DrRobotniksMeanBeanMachine::onFrame(void)
{
  /* Don't read the values until the game is loaded, so it reads the values properly */
  if (m_retro->booting())
    return;

  int64_t state, results, levelselect_val;

  m_retro->readValue(&state, DRMBM_STATE);
  m_retro->readValue(&results, DRMBM_RESULTS);
  m_retro->readValue(&levelselect_val, DRMBM_SELECTSTATE);

  if (state == 0x04 && !m_minigameActive)
    start();

  /* Set difficulty by minigame id */
  int8_t difficulty = m_minigame->minigame_id;
  int16_t wintarget = 2;

  if (levelselect_val == 0x01 && !m_difficultyApplied) {

    for (unsigned i = 0; i < 2; i++) {
      /* Randomize difficulty */
      if (m_minigame->scene_id == 0xEE) {
        difficulty = static_cast<int8_t>(DrRandom::instance().next() % 0x5);
      }

      m_retro->writeValueForFrames(difficulty, DRMBM_LEVELINDEX[i], 40);

      /* Assign this as selected */
      m_retro->writeValue(0x2E41, DRMBM_SELECT[i]);

      /* Mean Bean Machine uses a timer before it can begin the match,
      reduce it, but not too much to give the player a chance to see what difficulty they have */
      m_retro->writeValue(0x5000, DRMBM_TIMER[i]);

      if (m_players[m_slotToIndex[i]].control_type == DR_CONTROL_TYPE_CPU)
        m_retro->writeValueForFrames(m_cpuBehaviour, DRMBM_COM_STYLE, 80);
    }
    m_difficultyApplied = true;
  }


  if (results == 0x56 && !finishPending()) {
    int64_t score[2] = {};
    int16_t best = -1;

    for (unsigned i = 0; i < 2; i++) {
      m_retro->readValue(&score[i], DRMBM_WINS[i]);

      if (score[i] > best)
        best = score[i];
    }

    for (unsigned i = 0; i < 2; i++) {
      if (score[i] == best)
        m_winnerIndex = m_slotToIndex[i];
    }

    if (best >= wintarget) {
      finish(150);
    } else {
      /* Restart the match until the win condition is matched with wintarget */
      m_retro->writeValue(0, DRMBM_ENDSCREEN);
      m_retro->writeValue(0, DRMBM_RESTART);
      m_difficultyApplied = false;
    }
  }
}

dr_minigame_result_t DrRobotniksMeanBeanMachine::result(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };

  if ((int)index == m_winnerIndex) {
    result.coins = 10;
  }

  return result;
}
